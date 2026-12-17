# Cinder Comet • Game mathematics

All numbers are for fictional credits. There is no cash value. A **cycle** starts with one paid spin and ends when its falls, selected feature and any crate choice have settled. A **unit** is the stake selected for that cycle, from 1 to 10 credits. Gross return includes the stake when it is returned. A gross award of one unit is a tie. Classic and Voyage awards are whole multiples of the current stake. Overdrive uses the stake history described below and can return less than one current stake.

Classic is designed to let the player continue indefinitely. The long-run estimates are slightly above one unit returned per unit spent. A short session can still run out. If the balance is below the chosen stake, the next paid start sets it to 1,000 before charging the stake. The bank saturates at 9,999,999. The return calculations exclude refills and clipping at the cap.

## Two return profiles

For the same fixed stake, Classic and Overdrive have the same paid boards, Ticket Junction probability, paylines and Freight progressive rules. Overdrive pays an additional feature. It makes its own draws, so the two modes diverge after ignition even with identical initial seeds. The modes share a balance, generator and four progressive meters. The scale meter advances exclusively on Overdrive paid starts. Timing, music, paint and Turbo do not enter the evaluator.

| Always choose | Classic | Overdrive |
|---|---:|---:|
| Sky Ride | 101.85% | 125.11% |
| Freight | 104.59% | 127.89% |

Each cell is the gross award divided by stake over 20 million one-credit paid cycles. These policy estimates include their respective bonuses. A changing choice pattern alters progressive values between hits. A variable stake can change the effective Overdrive return. Results exclude refills and wallet clipping.

Every raw dragon on a non-junction paid landing in Overdrive contributes a scale at that paid stake. Spend the oldest 40 scales, valuing the five walking-reel spins at the floor of their mean stake. Any excess scales belong to the triggering stake. This effectively consumes a queue using a count and a sum. The walking reel moves from five to one, fully expands before scoring and leaves no tickets. Each fall raises the shared multiplier by one up to ×8. Seven or more falls award a separate 100 times the bonus stake once. Nova leaves the Freight meters intact. See [the complete strip, bounds, analysis and test vectors](docs/OVERDRIVE.md) and [simulation output](docs/drive-simulation.txt).

## One spin

The first board has 15 independent weighted positions in the probability model. Each reel is a column of three cells. Each freshly drawn cell uses one byte. Surviving symbols retain their identity as they fall.

| ID | Symbol | Bytes out of 256 | 3 | 4 | 5 |
|---|---|---:|---:|---:|---:|
| 0 | Coal | 50 | 1 | 2 | 4 |
| 1 | Fire | 48 | 1 | 2 | 5 |
| 2 | Lamp | 42 | 1 | 3 | 6 |
| 3 | Moon | 38 | 2 | 4 | 8 |
| 4 | Crown | 32 | 2 | 5 | 10 |
| 5 | Train | 26 | 3 | 7 | 15 |
| 6 | Dragon | 9 | wild | wild | wild |
| 7 | Ticket | 11 | — | — | — |

With rows numbered 0 through 2 from the top, the paths are `00000`, `11111`, `22222`, `01210` and `21012`. Pay once per path for the longest matching prefix starting at reel 1, minimum length 3. The first ordinary symbol sets the identity. Wilds can substitute on any reel. An all-wild prefix pays as Train. A ticket always breaks the line. Three wilds then Coal then Fire pay four Coal, since length wins over price. Overlapping lines each pay.

One step pays **stake × current multiplier × sum of line prices**. Clear the union of all winning cells once. Pack survivors to the bottom of each reel in order, drawing fresh cells from the lowest gap up, left reel first. A winning board can cause up to three falls. On the second fall the dragon turns the entire center column wild before scoring. The fourth evaluation pays and stops even if there is another match.

| Ruleset | Landing | Fall 1 | Fall 2 | Fall 3 |
|---|---:|---:|---:|---:|
| Paid | 1 | 2 | 3 | 4 |
| Sky Ride | 2 | 3 | 4 | 5 |
| Paid with Firebox | 1 | 3 | 4 | 5 |
| Sky Ride with Firebox | 2 | 4 | 5 | 6 |

Count tickets on the original landing before expansion. Three or more on a paid start open the junction **after** the line sequence. Tickets arriving on falls cannot trigger. Original positions are stored, so the Freight locks are well-defined even if the tickets moved or were replaced.

## The junction

**Sky Ride.** Start with five free spins. On each initial free landing, find the leftmost column containing at least one Dragon. If present, turn its three cells wild before scoring. Each free spin restarts its multiplier and can still ignite the center on fall two. Three or more original tickets on a free spin add two spins, truncated so that at most ten are played. No further junction opens. A free round can pay zero.

**Freight.** The paid landing's tickets lock one unit each at their original positions. Begin with three tries. Each try consumes one chance, then tests each vacant position independently with probability 16/256. A success immediately draws and locks its own number of units. A try that adds any locks restores the full count. Full board or no tries ends the respins.

| New cargo | 1 | 2 | 3 | 5 | 8 |
|---|---:|---:|---:|---:|---:|
| Bytes out of 256 | 200 | 36 | 12 | 6 | 2 |

Choose one of three sealed crates. The awards 1, 2 and 3 are permuted before input. Reject bytes 252–255 and use the residue modulo 3 and parity of the accepted byte to select one of six arrangements. The chosen crate really changes the result. The order persists through a restart. The Freight award is the sum of locked values, chosen crate and highest qualifying jackpot, all multiplied by the stake. There is no cascade multiplier on Freight.

**Voyage.** Sky Sail starts Sky Ride at seven spins, keeping the ten-spin cap. Magnet changes the initial and reset count in Freight to four. Firebox adds one to all fall multipliers, including free-spin falls. One charm applies at a time. None changes base symbol weights. The six branch relics and three forged relics affect mileage or the final duel exclusively. The duel grants a route completion and cosmetics without changing the wallet or consuming random bytes. The charm scenarios below are conditional estimates for continuous play with the named charm.

## Progressives

Meters store stake units, shared across all modes. An eight-bit paid-start counter advances on every paid spin before scoring. Every multiple of the listed interval, including counter wrap to zero, adds one unit up to the cap. Only the winning meter resets to its floor at crate settlement. A stake change scales the displayed credits. Free spins, respins and button presses never tick a meter.

| Tier | Final locks | Floor | Interval | Cap | Probability per Classic paid start if always choosing Freight |
|---|---:|---:|---:|---:|---:|
| MINI | 11–12 | 5 | 32 | 12 | 0.370619% |
| MINOR | 13 | 12 | 64 | 25 | 0.096738% |
| MAJOR | 14 | 25 | 128 | 60 | 0.043791% |
| GRAND | 15 | 80 | 256 | 200 | 0.011021% |

Only Freight pays these four progressive jackpots. Always choosing Sky Ride makes these probabilities zero. With mixed choices, the same meters grow between hits, so the expected progressive amount depends on the choice policy.

## Derivation

[The reference model](tests/theory.py) uses independent byte draws, enumerates weighted outcomes and solves the finite bonus recurrences. Its results are numerical evaluations of the model.

* The ticket count is binomial with 15 trials and success probability 11/256. The chance of at least three is **0.0244863156**, about one junction in 40.84 paid starts.
* Sum price times probability over all 8⁵ single paths, then multiply by five. Overlap preserves linearity of expectation. The first paid board returns **0.3938124763** units on average. Free play conditions on which column first contains a Dragon, including the possibility of none. Expansion occurs with probability 1 − (247/256)¹⁵ = **0.4154053733**. The first free board returns **1.3545333663** units including its ×2.
* To compute any-line probability, enumerate the first two columns, then exclude third-column symbols that finish any candidate path. Retain the counts of raw tickets. The last two reels can add tickets but cannot create a missing three-match. Accounting for the first free wild expansion yields first-board hit probabilities **0.1938406981** paid and **0.2637672195** free.
* For free spins, one play consumes a spin, then independently of earlier boards adds two with the trigger probability. Recurse on played and remaining counts to ten. The mean is **5.256293** plays, or **7.337375** with Sky Sail. The zero-award probability uses the joint no-hit and ticket distribution at each step, giving **20.2425%** in Classic. This gives full-cycle gross hit rates of **21.1243%** choosing Sky Ride and **21.5659%** choosing Freight.
* With n gaps and r tries, the number k of new locks is binomial with parameters n and 1/16. A miss goes to (n, r−1). A hit goes to (n−k, reset). Stop at n=0 or r=0. Weight the terminal distributions over the initial ticket count conditional on a trigger. The means are **8.9735** respins and **7.8605** locks. Each added lock averages 354/256 units. The crate averages two.
* For a fixed always-Freight policy let h be a tier's hit probability per paid start, d its interval and m the cap minus floor. The inter-hit time is geometric. Averaging its truncated tail over the d possible starting phases gives expected increments at a hit of **[1 − (1−h)^(dm)] / (dh)**. This is a stationary estimate. Fresh meters begin at their floors. The mean conditional jackpot contribution per Freight event is **3.539969**, bringing total expected Freight to **15.206359**. Magnet raises total expected Freight to **20.587648**.

### Return and volatility

Consecutive falls are dependent because surviving cells retain information about past wins. [An independent implementation](tests/cascade_ref.c) uses set intersection for matches, a different generator and a separate gravity implementation. In 20 million standalone rolls of each type, the extra return from falls alone was **0.2797493 ± 0.0005113** paid and **1.3268368 ± 0.0014119** free, with one estimated standard error. Thus the reference estimate combines exact initial expectations and bonus probabilities with sampled fall expectations. It is not a closed-form calculation of the entire game.

Let B and F be the expected sums over all four evaluations of one paid or free board. With trigger probability p the cycle means are **B + p × E[free count] × F** or **B + p × E[Freight]**. The free count depends on previous rolls, but each newly started roll uses fresh draws. The Classic reference estimates are **1.01867** and **1.04591**. Sampling error from the independent fall check is about 0.00054 and 0.00051 respectively.

[The simulator](tools/simulate.c) links [the actual engine](src/engine.c). Each row below is a run of 20,000,000 paid cycles at one credit using seed `0x1234abcd`, continuing meters, the specified fixed policy and crate 0. The shared seed intentionally pairs comparisons. These are eight scenarios, not 160 million statistically independent observations. Sky Sail has no effect on Freight. Magnet has no effect on Sky Ride.

| Rules | Choice | Reference estimate | Observed return | Standard deviation in units | Gross hit | Net gain | Largest observed |
|---|---|---:|---:|---:|---:|---:|---:|
| Classic | Sky Ride | 1.01867 | 1.01846 | 4.4179 | 21.123% | 13.054% | 215 |
| Classic | Freight | 1.04591 | 1.04592 | 4.1350 | 21.553% | 13.509% | 230 |
| Sky Sail | Sky Ride | 1.15531 | 1.15410 | 5.1884 | 21.333% | 13.275% | 233 |
| Sky Sail | Freight | 1.04591 | 1.04592 | 4.1350 | 21.553% | 13.509% | 230 |
| Magnet | Sky Ride | 1.01867 | 1.01846 | 4.4179 | 21.123% | 13.054% | 215 |
| Magnet | Freight | 1.17768 | 1.17732 | 4.9191 | 21.562% | 13.521% | 185 |
| Firebox | Sky Ride | 1.17179 | 1.17148 | 5.3818 | 21.123% | 13.054% | 266 |
| Firebox | Freight | 1.15280 | 1.15256 | 4.6689 | 21.553% | 13.509% | 230 |

The Classic Sky Ride run saw 489,927 junctions. The first, second and third paid falls occurred on 19.3832%, 2.6219% and 1.5774% of starts. The 2,575,045 free rolls included 62,981 raw retrigger patterns and averaged 5.256 rolls per event. The Classic Freight run saw 490,020 junctions and paid 74,675 MINI, 19,555 MINOR, 8,694 MAJOR and 2,239 GRAND prizes. The mean number of locks was 7.8701.

| Gross units | 0 | 1 | 2–4 | 5–9 | 10–24 | 25–49 | 50–99 | 100+ |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Classic Sky Ride | 15,775,318 | 1,613,907 | 1,649,612 | 446,354 | 358,713 | 125,357 | 29,282 | 1,457 |
| Classic Freight | 15,689,435 | 1,608,860 | 1,557,222 | 528,574 | 475,571 | 126,939 | 11,155 | 2,244 |

To measure longevity, split each stream into 20,000 blocks of 1,000 paid starts. Reset only the hypothetical bankroll between blocks, with no refills inside a block. From a 1,000-credit bank at stake 10, 8,032 Sky Ride blocks and 5,686 Freight blocks touched zero. At stake 1 neither stream touched zero within a block. In-game refills remove any lockout.

## Limits and reproducibility

A single line evaluation across all five paths awards at most 75 units before the multiplier. With ×6 and a stake of 10 that is 4,500 credits, within 16 bits. A joint cycle needs 32 bits. A free round always ends after at most ten rolls. A successful Freight try fills at least one gap, so the initial twelve or fewer gaps allow at most 36 respins, or 48 with Magnet.

The reference model computes a tight bound under the independent-cell rules. On a triggering landing retain only three ticket positions. Allow every line to choose a shorter prefix voluntarily and give each paid prefix the highest possible price. This relaxes the constraints, so extra tickets or mismatched symbols cannot improve the bound. Propagate surviving tickets under gravity and clear the center on fall two. The maximum equals the value attained using Train for every ordinary cell. In a triggering free roll at most two tickets can disappear in the first wild expansion. The same calculation on one surviving ticket gives the retrigger bound.

| Sequence | Classic | Firebox |
|---|---:|---:|
| Paid, no junction | 750 | 975 |
| Paid, triggering junction | 555 | 720 |
| Free, no retrigger | 1,050 | 1,275 |
| Free, retrigger | 930 | 1,125 |

Five free starts need at least three retriggers to reach ten. The Classic maximum is **555 + 7 × 1,050 + 3 × 930 = 10,695 units**. Sky Sail needs only two and reaches 10,815. Firebox reaches **13,020 units**, or **130,200 credits** at stake 10. A Freight cycle with Firebox tops out at **720 + 3 + 12 × 8 + 3 + 200 = 1,022 units**. These are combinatorial ceilings. Tests construct the scoring paths directly. Finding a finite-generator seed that actually emits any such extremal path is a different question.

The game and main simulator use a 32-bit [xorshift generator](https://www.excamera.com/sphinx/article-xorshift.html) with shifts 13 left, 17 right, 5 left. Output is the sum of the upper two bytes modulo 256. A zero seed maps to `0x961ab35d`. The saved generator is deterministic, finite and intended only for offline play. The analytic model assumes ideal independent bytes. The engine uses no timing input during resolution. Animation, acceleration, stakes and sound do not alter draws. The independent fall cross-check uses SplitMix64.

Run from the repository root with a C11 compiler, Make and Python. The ROM checks also require the project toolchain and PyBoy.

```sh
make math
./build/simulate --all 20000000 0x1234abcd
cc -std=c11 -O3 tests/cascade_ref.c -lm -o build/cascade_ref
./build/cascade_ref
./build/simulate --seeds
./build/simulate --trace 0x2ad5305c 1 0 0
make rom-test
```

The trace arguments are seed, junction (0 Sky Ride, 1 Freight), crate index 0–2 and charm ID (0 Classic, 1 Sky Sail, 2 Magnet, 3 Firebox). The example pays 104 units with fresh meters, including an 80-unit GRAND. The host suite checks all 163,840 isolated path inputs, every nonempty gravity mask, payout limits, 300,000 cycles, stepwise replay, byte distribution and adjacent high-nibble pairs. The ROM suite compares emulator state at save calls with deterministic host traces using debugger hooks. These probes are external to the release game.
