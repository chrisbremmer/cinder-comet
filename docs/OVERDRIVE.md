# Dragon Overdrive

The dragon crosses the cabinet from right to left. Its first two stops can extend an existing match. Its last three can help build the three-symbol prefix itself. The heat from earlier wins carries forward, so the final stops can be the strongest.

## How to play

Select Dragon Overdrive to charge the scale meter while playing the [standard machine](../MATH.md). Every Dragon on the original paid board adds one scale, except on a landing with three or more tickets. A junction takes priority and awards no scales. Falls, expansions, Sky Ride, Freight and Overdrive itself never grant scales.

**40 scales** ignite five extra spins after the triggering paid board and its falls. Excess scales remain in the meter. If stakes changed while charging, each scale carries the stake that earned it. Divide the total of the 40 spent stakes by 40, rounding down. This is the stake for all five bonus spins and the secret jackpot. For example, 20 scales at stake 2 and 20 at stake 5 produce a bonus stake of 3. Changing the stake for the final scale cannot reprice the whole meter.

A fresh Dragon appears in the middle of reel 5, then 4, 3, 2 and 1 on successive spins. It expands to cover that reel before scoring. Normal line wins clear once per cell, survivors fall and the gaps refill. The Dragon behaves like three ordinary wild cells after expansion. No second column expands on these boards. There are no extra tickets or retriggers.

The first bonus spin starts at **×1**. Each actual fall adds one to the multiplier, up to **×8**. The multiplier survives between the five spins, including spins without a hit. A spin permits up to three falls. A hit on the third fall pays but does not cause another fall.

**Reach seven falls across the five spins** to win the secret **Nova jackpot** of **100 × the bonus stake** once, after the final spin. This fixed award leaves all four Freight meters intact. The regular line multiplier does not apply to it.

The win counter includes paid-board, bonus and jackpot credits. At mixed stakes the total can fall below the paid stake. The bank receives the gross award once at settlement, subject to the same balance cap as Classic.

## Rules and state

[The Drive module](../src/drive.c) runs in ROM bank 13. It calls the existing engine for the paid spin and any junction. Bonus boards use the existing path coordinates, prefix rules and actual price table fetched from bank 2. The host simulator and cartridge link the same C sources.

Each bonus landing draws fifteen bytes in reel-major order, then replaces the middle cell of the walking reel with the Dragon. Each empty position on a fall draws one byte, lowest gap first, from the same generator state as the paid machine. The six ordinary outcomes have these weights.

| Coal | Fire | Lamp | Moon | Crown | Train |
|---:|---:|---:|---:|---:|---:|
| 54 | 52 | 46 | 42 | 35 | 27 |

The [eight-byte Drive record](../src/drive.h) is saved alongside Engine. A charged paid spin first records the updated scale count and stake sum. At ignition the surplus carries its original triggering stake. The module deducts the spent scales, sets the bonus stake, and prepares the first roll in one transition. While active, the ordered phases are roll, expansion and zero to three falls. The final transition sets the secret award when eligible, clears the active flag and ends the cycle. Advancing an ended cycle does nothing. Presentation frames never consume gameplay randomness.

There are at most 15 falls and 25 board transitions in the bonus. Five maximum-price lines at ×8 and stake 10 award at most 6,000 credits in a step. With every fall taken, the sums of multipliers on the five spins are 10, 22, 31, 32 and 32. Thus a conservative bound on an entire Overdrive-triggering cycle is (750 + 75 × 127 + 100) × 10 = **103,750 credits**. Its total uses a 32-bit integer.

## Measurement

A paid cell earns one scale if it is a wild and the other 14 cells contain at most two tickets. Under independent draws, let T follow a binomial distribution with 14 trials and probability 11/256. Then expected scales per paid start are 15 × (9/256) × P(T ≤ 2) = **0.516679**. Because surplus carries forward, the long-run mean interval is **77.418 paid starts**. The interval for an individual meter varies.

The host run used 20,000,000 paid starts at stake 1 per policy with seed `0x1234abcd`. Each policy always took the indicated junction option. Freight always chose the left crate. Results use uncapped gross credits per paid start and exclude refills. The two scenarios share a seed. The jackpot rate and returns are measured estimates.

| Measure | Sky Ride | Freight |
|---|---:|---:|
| Paid starts | 20,000,000 | 20,000,000 |
| Scales collected | 10,335,051 | 10,332,922 |
| Overdrive events | 258,376 | 258,323 |
| Mean interval | 77.407 | 77.423 |
| Mean falls per event | 2.874 | 2.872 |
| Secret jackpots | 4,006 | 4,054 |
| Paid starts per secret jackpot | 4,993 | 4,933 |
| Standard game contribution | 1.01958 | 1.04678 |
| Overdrive line contribution | 0.21149 | 0.21184 |
| Secret jackpot contribution | 0.02003 | 0.02027 |
| **Total gross return** | **1.25110** | **1.27889** |
| Standard deviation in stakes | 5.602 | 5.384 |
| At least stake back | 21.966% | 22.396% |
| Net gain | 13.984% | 14.445% |
| Largest observed cycle in stakes | 336 | 318 |

A second check looks at the raw landing before multipliers or falls. For a symbol with probability q, let r(n) be the number of ordinary reels among the first n. The chance of matching at least n cells on a given path with this symbol is q raised to r(n). Subtract the next length's probability to get an exact-length chance. Multiply by the price, sum over symbols and lengths, then multiply by five paths. This also explains why moving left is meaningful even before the multiplier rises.

| Walking reel | Expected raw units | Sky run | Freight run |
|---|---:|---:|---:|
| 5 | 0.3381 | 0.3378 | 0.3393 |
| 4 | 0.5471 | 0.5445 | 0.5476 |
| 3 | 1.5551 | 1.5599 | 1.5603 |
| 2 | 1.5551 | 1.5550 | 1.5550 |
| 1 | 1.5551 | 1.5549 | 1.5600 |

The meter adds around 23 credits per 100 credits played at constant stake. Sessions can still run out, especially at larger stakes. Refills remain free. Classic keeps its separate rules.

## Reproduce

From the repository root with a C11 compiler, run the following.

```sh
mkdir -p build
cc -std=c11 -O3 -Isrc src/engine.c src/drive.c tests/drive_test.c -o build/drive_test
./build/drive_test
cc -std=c11 -O3 -Isrc src/engine.c src/drive.c tools/drive_sim.c -lm -o build/drive_sim
./build/drive_sim 20000000 0x1234abcd
./build/drive_sim --seeds
```

The host suite compares 100,000 expanded boards to the original engine. It checks ten stakes, all 100 ordered stake switches, maximum single-step payout and jackpot boundaries. Its 400,000-cycle stream checks 682,095 state copies and replays. For a deterministic secret jackpot, begin with 39 scales valued at 39 credits total and seed `0x822607f2` at stake 1. The expected result is seven falls, 190 gross credits including the 100-credit secret jackpot, and final RNG state `0x91b6fbb9`.


For the integration test, build the game and run `tests/overdrive.py` with the project's PyBoy interpreter from the repository root. The suite opens the release ROM and uses disposable in-memory SRAM. Nine fixed vectors check walking order, persistent multipliers, zero payout, mixed-stake loss, carry, Nova history and the receipt totals. They include reboots during ignition, spinning, falling and expansion. A separate run starts with an empty meter and seed `0x1234abcd`. It takes Sky Ride on paid starts 24, 59 and 68, then reaches the first Overdrive on start 79 with a final balance of 1,054. These are emulator checks. They do not establish physical cartridge behavior.
