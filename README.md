# Cinder Comet

**A 256 KiB night train for Game Boy Color and ModRetro Chromatic.** A little dragon guards five spinning drums. Ride the moonlit express, fill the freight yard or cross three mountain stations before you run out of steam.

[Cartridge](https://github.com/chrisbremmer/cinder-comet/releases/download/v1.0.0/cinder-comet.gbc) · [Watch 55 seconds of play](https://github.com/chrisbremmer/cinder-comet/releases/download/v1.0.0/Cinder-Comet.mp4) · [Listen to the seven themes](https://github.com/chrisbremmer/cinder-comet/releases/download/v1.0.0/Cinder-Comet-suite.wav)

![The release ROM running in PyBoy. Title, Classic, Ticket Junction, Freight, the dragon column and a Mini Jackpot](docs/cinder-comet.png)

All credits are fictional. Play offline with no purchases, deposits, withdrawals, cash value or prizes. If your bank falls below your selected stake, the next spin gives you a free refill to 1,000 before the stake is deducted. The balance caps at 9,999,999.

## All aboard

Open [the ROM](dist/cinder-comet.gbc) with a color-capable emulator, or use the local preview below. Choose **Classic** to start spinning immediately. Choose **Voyage** to pick a charm and work towards Solar Summit. The machine saves automatically. On a cold boot it resumes an unfinished spin before returning control.

| Chromatic | Preview | Function |
|---|---|---|
| A | Z | Confirm, spin, shorten the current animation |
| B | X | Back, speed up the current feature during reel or lock animations |
| Left and Right | Arrow keys | Select stake 1–10, pick a track or choose a crate |
| Up | Up | Feature guide |
| Down | Down | Paytable, then A or arrows for more pages |
| Start | Enter | Conductor menu, records or title |
| Select | Shift | Music, effects, quick spin, reduced motion, reduced flashing and paint |

Click the preview to focus it and enable sound if necessary.

## How the train works

![Reel movement captured from the compiled cartridge](docs/spin.gif)

Follow a row, V or inverted V from the left. Match at least three. Gold corners mark the paying cells. Winners clear together and survivors drop. Each fall adds a multiplier step. On **fall two**, the dragon climbs out of the firebox and takes over the center drum. The last possible evaluation comes after fall three. WIN is the gross award including any returned stake. A one-stake payout breaks even.

**Three tickets anywhere on the initial board** open Ticket Junction after the falls.

- **Sky Ride** gives five free spins starting at ×2. The first dragon grows to fill its reel. Three more tickets add two spins, up to ten in all.
- **Night Freight** keeps the original ticket positions. Every new numbered core restores three tries. Pick one of three sealed crates for an extra ×1, ×2 or ×3. The best qualified jackpot pays once. Eleven locks reach Mini, thirteen Minor, fourteen Major and all fifteen Grand. The rotating display shows current values at your stake.

**Voyage** gives you twelve paid starts per station to earn 10, 13 and 16 miles. Each ticket or wild on a fresh paid or free landing adds a mile. Each fall adds one more. Sky Sail starts a Sky Ride with seven spins. Magnet raises the Freight reset to four. Firebox adds another multiplier step to every fall. Pick a new charm at each station. A saved trip can wait while you play Classic. Earn Frost paint after 25 spins, or unlock both Frost and Rose by reaching the summit. The Log Book tracks eight badges, a souvenir case and your records.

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

Run `python3 art/cinder.py` to redraw the indexed masters before building. `make math` runs the host tests. `make sim` runs a smaller paired simulation. For a deterministic development cartridge use `make replay seed=0x2ad5305cUL`, open `build/replay.gbc` with a fresh save, choose Classic, spin, choose Freight, then open the left crate. The release contains no seed selector. See [TESTING.md](TESTING.md) for precise input and capture details.

The cartridge targets CGB-only MBC5 with 8 KiB battery-backed RAM. Emulator verification is complete for the scenarios listed in the test record. Physical Chromatic compatibility, speaker sound and real cartridge save retention still need a device check.
