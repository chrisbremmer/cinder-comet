"""Compare compiled CGB gameplay, SRAM restarts and native host traces.
Run from repo root with a fresh make and build/simulate. Never opens a user save.
"""
from io import BytesIO
from pathlib import Path
import subprocess
import sys

from pyboy import PyBoy

ROM = Path("dist/cinder-comet.gbc").read_bytes()
SYM = {line.split()[1][1:]: int(line.split()[2], 16)
       for line in Path("dist/cinder-comet.noi").read_text().splitlines()
       if line.startswith("DEF _")}
SIM = sys.argv[1] if len(sys.argv) > 1 else "build/simulate"
P = SYM["p"]
PHASES = "idle roll fall expand choice hold pick done".split()
LOBBY, READY, ROLL, FALL, FLARE, MARK, FORK, HOLD, PICK = range(9)
# SDCC uses packed structs. 'p' begins with the 72-byte Engine, then cash
# and paid-start count. This also catches unintended SRAM schema changes.


def word(mem, start, size=1):
    return int.from_bytes(bytes(mem[P+start:P+start+size]), "little")


def digits(mem, start, length):
    return "".join(map(str, mem[P+start:P+start+length]))


def state(mem):
    return {"phase": PHASES[word(mem, 55)], "rng": f"{word(mem, 0, 4):08x}",
            "mode": str(word(mem, 58)), "board": digits(mem, 22, 15),
            "marks": f"{word(mem, 18, 2):04x}", "fall": str(word(mem, 59)),
            "mult": str(word(mem, 60)), "dragon": str(word(mem, 61)),
            "t": str(word(mem, 62)), "left": str(word(mem, 63)),
            "held": str(word(mem, 66)), "tries": str(word(mem, 65)),
            "cargo": digits(mem, 37, 15), "crates": digits(mem, 52, 3),
            "paid": str(word(mem, 16, 2)), "gross": str(word(mem, 4, 4)),
            "tier": str(word(mem, 67))}


def reference(seed, route, crate):
    lines = subprocess.check_output(
        [SIM, "--trace", hex(seed), str(route), str(crate), "0"], text=True)
    expected = []
    for line in lines.splitlines():
        name, *tokens = line.split()
        row = {"phase": name}
        for item in tokens:
            if item.startswith("x"):
                row["mult"] = item[1:]
            else:
                key, value = item.split("=", 1)
                row[key] = value
        expected.append(row)
    return expected


def hook(gb, name, callback):
    addr = SYM[name]
    gb.hook_register(addr >> 16, addr & 65535, callback, gb)


def start(sram=None, capture=None):
    gb = PyBoy(BytesIO(ROM), ram_file=BytesIO(sram) if sram else None,
               window="null", sound_emulated=True)
    gb.set_emulation_speed(0)
    if capture:
        hook(gb, "save", capture)
    gb.tick(160)
    if gb.memory[SYM["stage"]] == LOBBY:
        press(gb, "a")
    return gb


def press(gb, key):
    gb.button_press(key)
    gb.tick(2)
    gb.button_release(key)
    gb.tick(3)


def restart(gb, capture=None):
    sram = BytesIO()
    gb.stop(ram_file=sram)
    assert len(sram.getvalue()) >= 8192
    return start(sram.getvalue(), capture)


def case(seed, route=0, crate=1, cycle=None, quick=False, stake=1, bank=1000):
    expected = reference(seed, route, crate)
    for row in expected:
        for key in ("paid", "gross"):
            row[key] = str(stake * int(row[key]))
    recorded = []
    gb = start()
    for _ in range(250):
        if gb.memory[SYM["stage"]] == READY:
            break
        gb.tick()
    assert gb.memory[SYM["stage"]] == READY, "startup did not reach the cabinet"
    gb.tick(4)  # Allow the prior confirm button to be released after the transition.
    assert word(gb.memory, 72, 4) == 1000

    def inject(console):
        # A debugger-only change immediately before the first paid draw.
        console.memory[P:P+4] = list(seed.to_bytes(4, "little"))

    def capture(console):
        if word(console.memory, 55) == 0:
            return
        row = state(console.memory)
        if not recorded or row != recorded[-1]:
            recorded.append(row)

    if stake == 10:
        press(gb, "left")
        gb.tick(12)
    assert word(gb.memory, 106) == stake
    if bank != 1000:
        gb.memory[P+72:P+76] = list(bank.to_bytes(4, "little"))
    hook(gb, "engine_spin", inject)
    hook(gb, "save", capture)
    if quick:
        gb.memory[P+109] = int(quick)
    press(gb, "a")
    cycled = fork = picked = False
    for frame in range(5200):
        stage = gb.memory[SYM["stage"]]
        if stage == READY and word(gb.memory, 55) == 7:
            break
        if (cycle and not cycled and recorded and
                ((cycle == "free" and stage == ROLL and recorded[-1]["mode"] == "1")
                 or (cycle == "hold" and stage == HOLD and len(recorded) > 6)
                 or (cycle == "pick" and stage == PICK)
                 or (cycle == "fork" and stage == FORK))):
            gb.tick(3)
            gb = restart(gb, capture)
            cycled = True
            continue
        if stage == FORK and not fork:
            gb.tick(5)
            if route:
                press(gb, "right")
            press(gb, "a")
            fork = True
        elif stage == PICK and not picked:
            gb.tick(5)
            if crate != 1:
                press(gb, "left" if crate == 0 else "right")
            press(gb, "a")
            picked = True
        else:
            gb.tick()
    else:
        raise AssertionError((hex(seed), "timeout", stage, recorded[-2:]))
    assert not cycle or cycled, cycle
    assert len(recorded) == len(expected), (hex(seed), [r["rng"] for r in recorded], [r["rng"] for r in expected])
    for i, (seen, want) in enumerate(zip(recorded, expected)):
        diff = {k: (seen[k], v) for k, v in want.items() if seen[k] != v}
        assert not diff, (hex(seed), i, "ROM versus host", diff)
    gross, tier = int(expected[-1]["gross"]), int(expected[-1]["tier"])
    total = min(9999999, (1000 if bank < stake else bank) - stake + gross)
    for _ in range(2):
        assert word(gb.memory, 72, 4) == total, (hex(seed), "cash", word(gb.memory, 72, 4), total)
        assert word(gb.memory, 76, 4) == 1
        assert word(gb.memory, 55) == 7
        assert word(gb.memory, 106) == stake
        assert word(gb.memory, 80, 4) == gross
        slip=sum(word(gb.memory,i,4) for i in (132,136,140))
        if word(gb.memory,58)==2:slip+=word(gb.memory,16,2)
        assert slip==gross, (slip,gross)
        assert word(gb.memory,144)==sum(r["phase"]=="fall" for r in expected)
        assert word(gb.memory, 69, 2) == (0, 5, 12, 25, 80)[tier] * stake
        for j in range(4):
            assert word(gb.memory, 84 + j*4, 4) == int(j+1 == tier)
        if _ == 0:
            gb = restart(gb)
            gb.tick(60)
    gb.stop(False)
    print(f"PASS {seed:08x} route {route} crate {crate} restart {cycle or '-'} "
          f"fast {int(quick)} stake {stake} steps {len(recorded)} cash {total}", flush=True)


if __name__ == "__main__":
    for vector in (0x1a24d3b5, 0x767a5629, 0x8d8fb6c6, 0xf6149231):
        case(vector)
    case(0xdba10702, cycle="free")
    case(0xdba10702, 1, cycle="fork")
    for jackpot in (0xc5096fc6, 0x3b194c8e, 0xa8635799):
        case(jackpot, 1, 0)
    case(0x2ad5305c, 1, 0, "hold")
    case(0x2ad5305c, 1, 2, "pick")
    case(0x2ad5305c, 1, 0, quick=True)
    case(0x2ad5305c, 1, 0, quick=2)
    case(0xdba10702, quick=2)
    case(0x2ad5305c, 1, 0, stake=10)
    case(0xdba10702, 0, cycle="free", stake=10)
    case(0x1a24d3b5, bank=9, stake=10)
    case(0x8d8fb6c6, bank=9999999, stake=10)
