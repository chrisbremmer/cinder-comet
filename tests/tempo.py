"""Measure the actual award loop through the same seed hooks as rom_math.py.

The player receives one update per finish(). Particle animation should leave
room for the score even with all 32 effects objects and large numeral redraws.
The test excludes scene changes and uses the compiled ROM with sound enabled.
"""
from collections import Counter
from rom_math import P, SYM, FORK, PICK, READY, start, hook, press, word

AWARD = 10

def sample(seed):
    gb = start()
    try:
        gb.tick(24)
        assert gb.memory[SYM["stage"]] == READY
        def before_spin(console):
            console.memory[P:P+4] = list(seed.to_bytes(4, "little"))
        hook(gb, 'engine_spin', before_spin)
        press(gb, 'a')
        chosen = opened = active = False
        counts = Counter()
        for _ in range(5000):
            stage = gb.memory[SYM["stage"]]
            if stage == FORK and not chosen:
                gb.tick(12)
                press(gb, 'right')
                press(gb, 'a')
                chosen = True
            elif stage == PICK and not opened:
                gb.tick(12)
                press(gb, 'left')
                press(gb, 'a')
                opened = True
            elif stage == READY and word(gb.memory, 55) == 7:
                break
            else:
                step = gb.memory[SYM["step"]]
                last = gb.memory[SYM["frame"]]
                gb.tick(1, True, True)
                if stage == AWARD and gb.memory[SYM["stage"]] == AWARD:
                    # Count intervals while objects and score are advancing.
                    # Ignore transitions before the first and after the last.
                    end = 90 + 18 * word(gb.memory, 67)
                    active |= step == 1
                    if active and step < end:
                        counts[(gb.memory[SYM["frame"]]-last)&255] += 1
        else:
            raise AssertionError(('timeout',hex(seed)))
        tier = word(gb.memory, 67)
        print(f'Tier {tier} active updates {counts[1]}/{sum(counts.values())}')
        assert counts[1] >= 89 + 18 * tier
        assert counts[1] >= 0.90 * sum(counts.values())
        return tier
    finally:
        gb.stop(save=False)

if __name__ == "__main__":
    tiers = {sample(seed) for seed in (0xc5096fc6, 0x3b194c8e, 0xa8635799, 0x2ad5305c)}
    assert tiers == {1, 2, 3, 4}
