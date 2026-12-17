# Cinder Comet • Overdrive

**A 512 KiB night train for Game Boy Color and ModRetro Chromatic.** A fire dragon watches five spinning drums. Climb into the clouds, hold cargo for four progressive jackpots, duel a rival locomotive or wake the Star Dragon.

[Download v1.1.0](https://github.com/chrisbremmer/cinder-comet/releases/download/v1.1.0/cinder-comet.gbc) · [Watch a full Voyage](https://github.com/chrisbremmer/cinder-comet/releases/download/v1.1.0/Cinder-Comet-Voyage.mp4) · [See a staged Nova replay](https://github.com/chrisbremmer/cinder-comet/releases/download/v1.1.0/Cinder-Comet-Overdrive-QA.mp4) · [Listen to ten original themes](https://github.com/chrisbremmer/cinder-comet/releases/download/v1.1.0/Cinder-Comet-album.wav)

![PyBoy captures from the released game showing the title, reels, jukebox, route, duel, last spin, ignition, walking dragon and Nova jackpot](docs/cinder-comet.png)

All credits are fictional. Play offline with no purchases, deposits, withdrawals, cash value or prizes. If your bank falls below your selected stake, the next spin gives you a free refill to 1,000 before the stake is deducted. The balance caps at 9,999,999.

## All aboard

Open [the ROM](dist/cinder-comet.gbc) with a color-capable emulator, or use the local preview below. Choose **Classic** to start spinning immediately. Press Right once for **Voyage** or twice for **Overdrive**. A confirms the highlighted mode. The machine saves automatically. On a cold boot it resumes an unfinished spin before returning control.

| Chromatic | Preview | Function |
|---|---|---|
| A | Z | Confirm, spin, shorten the current animation |
| B | X | Last spin breakdown while idle, back in menus, speed up the current feature during reel or lock animations |
| Left and Right | Arrow keys | Select stake 1–10, pick a track or choose a crate |
| Up | Up | Feature guide |
| Down | Down | Paytable, then A or arrows for more pages |
| Start | Enter | Conductor menu, records, jukebox, relic case or title |
| Select | Shift | Music, effects, full, quick or turbo spin, reduced motion, reduced flashing and paint |

Click the preview to focus it and enable sound if necessary.

## How the train works

![Reel movement captured from the compiled cartridge](docs/spin.gif)

Follow a row, V or inverted V from the left. Match at least three. At full speed the dragon breathes a trail of fire across each paying line. Gold corners mark every cell to clear. Winners clear together and survivors drop. Each fall adds a multiplier step. On **fall two**, the dragon climbs out of the firebox and takes over the center drum. The last possible evaluation comes after fall three. WIN is the gross award including any returned stake. A one-stake payout breaks even.

**Three tickets anywhere on the initial board** open Ticket Junction after the falls.

- **Sky Ride** gives five free spins starting at ×2. The first dragon grows to fill its reel. Three more tickets add two spins, up to ten in all.
- **Night Freight** keeps the original ticket positions. Every new numbered core restores three tries. Pick one of three sealed crates for an extra ×1, ×2 or ×3. The best qualified jackpot pays once. Eleven locks reach Mini, thirteen Minor, fourteen Major and all fifteen Grand. The rotating display shows current values at your stake.

### Dragon Overdrive

In this mode, each dragon on a paid landing earns a scale unless the tickets open a junction. **40 scales** buy five extra spins. Your wild reel walks from right to left. Each fall raises a shared multiplier up to ×8. Reach **seven falls** to earn Nova, an extra 100 times the bonus stake. The game rounds the mean stake of the 40 scales down to whole credits. Spare scales carry over. The meter waits if you switch modes. [Overdrive math and replay](docs/OVERDRIVE.md)

| Mode | Always choose Sky Ride | Always choose Freight |
|---|---:|---:|
| Classic | 101.85% | 104.59% |
| Overdrive | 125.11% | 127.89% |

These are gross returns from 20 million paid starts per cell at stake one, including all free features. Refills and the balance cap are excluded. Most spins still return zero credits. Voyage depends on your starting charm. [Full math and distributions](MATH.md)

### Voyage

Choose Sky Sail for two extra starting free spins, Magnet for four Freight tries or Firebox for another multiplier step on falls. Choose one branch at each of three stops. You have 12 paid starts per stop. Each ticket or wild on a fresh paid or free landing adds one mile. Each fall adds one more. Route relics stack and their mileage bonuses apply immediately. Each upper route adds hull for the final duel, and each lower one adds heat.

| Leg | Upper route | Lower route | Permanent reward for clearing both across journeys |
|---|---|---|---|
| 1 | Gale Gate, 12 miles. Four Coal add one mile. | Brass Yard, 14 miles. Four Fire add two. | Twin Fang adds one damage per shot. |
| 2 | Pearl Coast, 18 miles. Four Lamp add one. | Ash Forge, 20 miles. Four Moon add two. | Compass starts each new stop two miles ahead. |
| 3 | Aurora Spire, 22 miles. Three Crown add one. | Night Market, 25 miles. Three Train add two. | Daystar adds three hull. |

At the summit, **Blackhorn** announces the next hit. Fire deals two damage and builds one heat. Guard blocks the hit and adds two heat. Blast spends three heat for six damage. A finishing blow prevents the return hit. The fight draws no credits and never touches the reel generator. Resume a trip from the title or leave it parked while playing another mode.

Open the **Log Book** to see trophies, cascade records and the last four jackpot amounts. Visit **Relic Case** to see what to collect next. Unlock Frost at 25 spins or a summit, Rose at a summit, Night after Overdrive and Jade by forging a relic.

### Saves

The built-in reader upgrades intact v1.0 SRAM automatically. Keep a copy before changing ROMs. The old release cannot read a new save, and cartridge programming may erase save RAM. Previously recorded totals remain intact. Detailed receipts, cascade records and individual jackpot entries begin in this version.

See [payout math](MATH.md), [creative studies](DESIGN.md), [engineering](ARCHITECTURE.md), [art](docs/ART.md), [music](docs/AUDIO.md), [verification](TESTING.md) and [the release notes](CHANGELOG.md).

## Build and preview

The tested build uses GBDK-2020 4.5.0, Python 3.13 with Pillow 12.3, Make, a C11 host compiler, NumPy and PyBoy 2.7. The default paths use the ModRetro Chromatic toolchain on macOS. From the repository root run these commands.

```sh
make
make check
make preview
```

Open the [local player](http://127.0.0.1:8765/) while the server runs. It uses GB Studio's installed Binjgb assets and copies the native ROM unchanged. Runtime files stay in the ignored build directory. The game source is GBDK C. There is no GB Studio project to import.

For other installations set paths first. The editor and browser runtime are optional for the ROM build.

```sh
export GBDK_HOME=/path/to/gbdk PYTHON=python3
python3 -m pip install 'Pillow>=11,<13' numpy 'pyboy==2.7.0'
make
make check
python3 tools/preview.py --data /path/to/gb-studio/appData
python3 -m http.server 8765 --bind 127.0.0.1 --directory build/web
```

Run `python3 art/cinder.py` and `python3 art/overdrive.py` to redraw the indexed masters before building. `make math` runs the host tests. `make sim` runs a smaller paired simulation. For a deterministic development cartridge use `make replay seed=0x2ad5305cUL`, open `build/replay.gbc` with a fresh save, choose Classic, spin, choose Freight, then open the left crate. The release contains no seed selector. See [TESTING.md](TESTING.md) for precise input and capture details.

The cartridge targets CGB-only MBC5 with 8 KiB battery-backed RAM. Emulator verification is complete for the scenarios listed in the test record. Physical Chromatic compatibility, speaker sound and real cartridge save retention still need a device check.
