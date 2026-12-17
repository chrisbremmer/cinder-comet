"""Reboot the compiled release ROM on torn, corrupt and wrapped SRAM snapshots.

The byte cuts model save.c's two seal-last writes. This is emulator fault
injection, not an electrical power-loss test on a flash cartridge.
"""
from binascii import crc_hqx
from io import BytesIO
from rom_math import ROM, SYM, P, READY, FORK, PICK, PyBoy, hook, start, press, word

PROFILE = int.from_bytes(ROM[SYM["profileSize"]:SYM["profileSize"]+2],"little")
assert 190 < PROFILE < 256
SIZE = PROFILE + 6
SLOTS = (0, 4096)
SEED = 0x2ad5305c


def wait(gb, wanted):
    for _ in range(3500):
        if gb.memory[SYM["stage"]] == wanted:
            gb.tick(3)
            return
        gb.tick()
    raise AssertionError(("timeout", wanted, gb.memory[SYM["stage"]]))


def finish(gb):
    out = BytesIO()
    gb.stop(ram_file=out)
    data = out.getvalue()
    assert len(data) >= 8192
    assert data[:SIZE] == data[4096:4096+SIZE], "mirror differs"
    assert data[0:2] == bytes([0xa9, 2])
    assert crc_hqx(data[1:SIZE-2], 0xffff) == int.from_bytes(data[SIZE-2:SIZE], "little")
    return data


def pending_pick():
    gb = start()
    wait(gb, READY)

    def inject(console):
        console.memory[P:P+4] = list(SEED.to_bytes(4, "little"))

    hook(gb, "engine_spin", inject)
    press(gb, "a")
    wait(gb, FORK)
    press(gb, "right")
    press(gb, "a")
    wait(gb, PICK)
    assert word(gb.memory, 72, 4) == 999 and word(gb.memory, 66) == 15
    return finish(gb)


def claim(data):
    gb = start(data)
    wait(gb, PICK)
    press(gb, "left")
    press(gb, "a")
    wait(gb, READY)
    assert word(gb.memory, 72, 4) == 1103 and word(gb.memory, 76, 4) == 1
    return finish(gb)


def boot(data):
    """Capture the ROM decoder output before the first game or menu action."""
    gb = PyBoy(BytesIO(ROM), ram_file=BytesIO(data), window="null", sound_emulated=False)
    gb.set_emulation_speed(0)
    results = []

    def inspect(console):
        results.append(bytes(console.memory[P:P+PROFILE]))

    hook(gb, "run", inspect)
    gb.tick(130, False)
    gb.stop(False)
    assert len(results) == 1
    return results[0]


def rewrite(data, start, offset, change):
    out = bytearray(data)
    out[start+offset:start+offset+len(change)] = change
    crc = crc_hqx(out[start+1:start+SIZE-2], 0xffff)
    out[start+SIZE-2:start+SIZE] = crc.to_bytes(2, "little")
    return bytes(out)


def counter(data, seq):
    for start in SLOTS:
        data = rewrite(data, start, 2, seq.to_bytes(2, "little"))
    return data


def check_interrupts(before, after):
    old, new = before[4:4+PROFILE], after[4:4+PROFILE]
    data = bytearray(before)
    assert boot(data) == old
    cuts = 1
    # With equally fresh records the ROM selects the second slot, so the
    # next save writes the first slot first. Include every partial memcpy.
    for start in SLOTS:
        data[start] = 0
        for length in range(SIZE):
            if length:
                data[start+length] = after[start+length]
            assert boot(data) == (new if start else old), (start, length)
            cuts += 1
        data[start] = 0xa9
        assert boot(data) == new
        cuts += 1
    print(f"PASS {cuts} simulated byte cuts across both copies, restored by compiled ROM", flush=True)


def check_corruption(data):
    expected = data[4:4+PROFILE]
    for start in SLOTS:
        # A different, newer record must win before corruption. This forces
        # the decoder to reject the changed slot instead of winning a tie.
        sequence = (int.from_bytes(data[2:4], "little")+1000) & 65535
        fresh = rewrite(data, start, 2, sequence.to_bytes(2, "little"))
        fresh = rewrite(fresh, start, 76, (1234).to_bytes(4, "little"))
        assert boot(fresh) == fresh[start+4:start+4+PROFILE]
        assert boot(fresh) != expected
        for offset in (0, 1, 2, 3, 4, 26, 59, 76, 80, SIZE-2, SIZE-1):
            bad = bytearray(fresh)
            bad[start+offset] ^= 1
            assert boot(bad) == expected, (start, offset)
        # A forged CRC does not legitimize an unknown version or invalid phase.
        for offset, invalid in ((1, 99), (4+123, 3), (4+126, 55), (4+68, 3), (4+22, 8), (4+55, 255), (4+106, 0)):
            assert boot(rewrite(fresh, start, offset, bytes([invalid]))) == expected
    bad = bytearray(data)
    for start in SLOTS:
        bad[start+76] ^= 1
    fallback = boot(bad)
    assert int.from_bytes(fallback[72:76], "little") == 1000
    assert fallback[55] == 0 and fallback[76:80] == bytes(4)
    print("PASS single-slot bit errors, unsupported version, invalid stake/phase, dual-corrupt reset")


def main():
    pending = pending_pick()
    paid = claim(pending)
    check_corruption(paid)
    check_interrupts(pending, paid)
    old = counter(pending, 65535)
    wrapped = claim(old)
    assert wrapped[2:4] == bytes(2)
    for a, b in ((old, wrapped), (wrapped, old)):
        assert boot(a[:4096]+b[4096:]) == wrapped[4:4+PROFILE]
    print("PASS 65535 to 0 rollover and newest-record selection in either slot")


if __name__ == "__main__":
    main()
