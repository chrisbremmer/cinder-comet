"""Release-ROM tests. All cartridge and save data stays in memory.

Use debugging hooks only to put the machine one scale below ignition and
choose the PRNG vector. Play, overlays, awards and SRAM saves use ROM code.
"""
from io import BytesIO
from rom_math import ROM, SYM, P, READY, ROLL, FALL, FLARE, FORK, PyBoy, hook, press, word

IGNITE = 19
MODE = 123
CHARGE = 124
SCALES = 126
ACTIVE = 128
FALLS = 129
SECRET = 130
DRIVE_STAKE = 131
LAUNCHES = 150
STARS = 154


def open_rom(image=None, capture=None):
    gb = PyBoy(BytesIO(ROM), ram_file=BytesIO(image) if image else None,
               window="null", sound_emulated=True)
    gb.set_emulation_speed(0)
    if capture:
        hook(gb, "save", capture)
    gb.tick(165)
    return gb


def power_cycle(gb, capture=None):
    image = BytesIO()
    gb.stop(ram_file=image)
    assert len(image.getvalue()) >= 8192
    return open_rom(image.getvalue(), capture)


def select_mode(gb):
    press(gb, "right")
    press(gb, "right")
    press(gb, "a")
    for _ in range(240):
        if gb.memory[SYM["stage"]] == READY:
            break
        gb.tick()
    gb.tick(6)
    assert gb.memory[SYM["stage"]] == READY and gb.memory[SYM["hot"]] == 1


def case(seed, gross, rng, falls, remaining=0, stake=1, fuel=39,
         interrupt=None, quick=False):
    gb = open_rom()
    select_mode(gb)
    if stake == 10:
        press(gb, "left")
        gb.tick(12)
    assert word(gb.memory, 106) == stake

    def inject(console):
        mem = console.memory
        mem[P:P+4] = list(seed.to_bytes(4, "little"))
        mem[P+CHARGE:P+CHARGE+2] = list(fuel.to_bytes(2, "little"))
        mem[P+SCALES] = 39

    snapshots = []

    def capture(console):
        mem = console.memory
        if word(mem, 58) != 3:
            return
        row = tuple(word(mem, i) for i in (55, 64, 63, 61, 60, FALLS, ACTIVE))
        if not snapshots or row != snapshots[-1]:
            snapshots.append(row)

    hook(gb, "drive_spin", inject)
    hook(gb, "save", capture)
    if quick:
        gb.memory[P+109] = 1
    press(gb, "a")
    restarted = ignited = False
    for _ in range(6000):
        stage = gb.memory[SYM["stage"]]
        if stage == READY and word(gb.memory, 55) == 7:
            break
        if stage == IGNITE:
            ignited = True
        if (interrupt is not None and stage == interrupt and
                word(gb.memory, ACTIVE) and not restarted and
                (interrupt == IGNITE or word(gb.memory, 64) >= 2)):
            gb.tick(3)
            gb = power_cycle(gb, capture)
            restarted = True
            assert word(gb.memory, MODE) == 2
        else:
            gb.tick()
    else:
        raise AssertionError(("timeout", hex(seed), stage, snapshots[-2:]))
    assert ignited and (interrupt is None or restarted)
    assert snapshots[-1][0] == 7 and snapshots[-1][6] == 0
    sequence = [(phase, used, dragon) for phase, used, _, dragon, *_ in snapshots
                if phase in (1, 3)]
    assert sequence == [(phase, used, 6-used)
                        for used in range(1, 6) for phase in (1, 3)], sequence
    assert sum(s[0] == 2 for s in snapshots) == falls
    for phase, used, left, dragon, mult, count, active in snapshots:
        assert used+left == 5 and (phase == 7 or active)
        assert mult == min(8, count+1)
    for turn in range(2):
        mem = gb.memory
        assert word(mem, 55) == 7 and word(mem, 58) == 3
        assert word(mem, 0, 4) == rng
        assert word(mem, 4, 4) == gross
        assert word(mem, 72, 4) == 1000-stake+gross
        assert word(mem, 76, 4) == 1 and word(mem, 80, 4) == gross
        assert word(mem, SCALES) == remaining
        assert word(mem, CHARGE, 2) == remaining*stake
        assert word(mem, FALLS) == falls
        assert word(mem, DRIVE_STAKE) == (fuel+stake)//40
        assert word(mem, SECRET) == (falls >= 7)
        assert word(mem, 69, 2) == (falls >= 7)*word(mem, DRIVE_STAKE)*100
        assert word(mem, LAUNCHES, 4) == 1
        assert word(mem, STARS, 4) == (falls >= 7)
        assert sum(word(mem, off, 4) for off in (132, 136, 140)) + word(mem, 69, 2) == gross
        if falls >= 7:
            assert word(mem, 159, 4) == 1 and word(mem, 165) == 5
            assert word(mem, 163, 2) == word(mem, 69, 2)
        assert all(word(mem, 84+4*i, 4) == 0 for i in range(4))
        if turn == 0:
            gb = power_cycle(gb)
    gb.stop(False)
    print(f"PASS Drive {seed:08x} stake {stake}, gross {gross}, falls {falls}, "
          f"rollover {remaining}, restart {interrupt}, quick {quick}", flush=True)


def natural_charge():
    """Fill a completely empty meter. Only the first RNG state is injected."""
    gb = open_rom()
    select_mode(gb)
    gb.memory[P:P+4] = list((0x1234abcd).to_bytes(4, "little"))
    gb.memory[P+109] = 1  # Quick animation without modifying any outcomes.
    assert word(gb.memory, SCALES) == word(gb.memory, CHARGE, 2) == 0
    forks = []
    for spin in range(1, 80):
        press(gb, "a")
        for _ in range(4200):
            stage = gb.memory[SYM["stage"]]
            if stage == READY and word(gb.memory, 76, 4) == spin and word(gb.memory, 55) == 7:
                break
            if stage == FORK and spin not in forks:
                forks.append(spin)
                gb.tick(6)
                press(gb, "a")
            else:
                gb.tick()
        else:
            raise AssertionError(("natural run timeout", spin, stage))
        assert word(gb.memory, LAUNCHES, 4) == (spin == 79)
        if spin in (31, 78, 79):
            cash, count, rng = {31: (1068, 14, 0x884958b1),
                                78: (1054, 39, 0x3b0b9431),
                                79: (1054, 0, 0x94f86e3d)}[spin]
            assert word(gb.memory, 72, 4) == cash
            assert word(gb.memory, SCALES) == word(gb.memory, CHARGE, 2) == count
            assert word(gb.memory, 0, 4) == rng
        gb.tick(3)
    assert forks == [24, 59, 68]
    gb.stop(False)
    print("PASS natural Drive charge, 79 starts, three junctions, credit and RNG checkpoints")


if __name__ == "__main__":
    case(0xb7d8a640, 15, 0x4ede604c, 3)
    case(0x5ee14e5e, 20, 0xd8dcfc8b, 2, remaining=2, interrupt=IGNITE)
    case(0x9b5041d0, 0, 0xd9c45559, 0, interrupt=ROLL)
    case(0x6b10a755, 30, 0xd9998631, 6)
    case(0x822607f2, 190, 0x91b6fbb9, 7, interrupt=FALL)
    case(0x822607f2, 190, 0x91b6fbb9, 7, quick=True)
    case(0x822607f2, 1900, 0x91b6fbb9, 7, stake=10, fuel=390, interrupt=FLARE)
    case(0x5ee14e5e, 38, 0xd8dcfc8b, 2, stake=10, remaining=2)
    case(0x3987bb89, 5, 0x3718b539, 2, stake=10)
    natural_charge()
