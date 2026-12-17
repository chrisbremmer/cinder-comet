# Hardware plan

[Chromatic](https://modretro.com/pages/explore-chromatic) has a 160 × 144 display and accepts Game Boy Color cartridges. Target a color-only MBC5 with battery RAM. Use native GBDK 4.5, the version in the ModRetro toolchain. [GB Studio](https://www.gbstudio.dev/docs/project-editor/scenes/limits/) with a custom engine worked in Degen Dungeon, including its previous hardware boot counter. Our cabinet needs control of both VRAM banks and every tile every frame. Tidal Redline demonstrated direct GBDK, PyBoy controllers, an exact-ROM Binjgb preview and a short assembly raster effect. A [pure assembly build](https://rgbds.gbdev.io/docs/) would complicate sharing C math with the simulator. Reserve a hybrid implementation for a measured bottleneck. Neither earlier game contributes code or graphics.

[GBDK banking](https://gbdk.org/docs/api/docs_rombanking_mbcs.html) keeps the lower 16 KiB fixed. Allocate numbered banks for calculation, sound, artwork and screens. A banked function cannot read arbitrary banked art directly. Copy live data before switching banks. Cartridge RAM uses a separate enable latch. The CGB has 32 KiB of working RAM with 8 KiB visible, two 8 KiB video banks and eight four-color palettes each for backgrounds and objects. See [memory and timing](https://mgba-emu.github.io/gbdoc/) and [rendering](https://eldred.fr/pandocs/Rendering.html).

The nominal frame is 70,224 dots or about 59.73 Hz. Double speed gives 140,448 CPU clocks before stalls, including 9,120 clocks in VBlank. A scanline interrupt can split horizontal bands. Five side-by-side reels would need independent vertical offsets within the same line. Rendering all icons as sprites would require 15 objects across against a ten-per-line limit and 40 total. Instead keep all 135 reel tiles in the BG. Precompute sub-tile phases of each icon. Build the tile numbers and palette attributes in two aligned 32 × 18 WRAM planes and DMA them to the screen during VBlank. The theoretical copy cost for 72 blocks is about 2,304 dots plus setup. Spend the objects on particles, animated glints and hit markers. Use screens with independent tile sets for the big illustrations.

Theoretical budgets do not measure any game's sustained frame rate. See TESTING.md for measured limits and open hardware checks.

## Shipping layout

| Bank | Purpose |
|---|---|
| Fixed | Startup, profile, controller sampling, palette and tile-map DMA, drawing primitives, ink tables |
| 1 / 2 / 3 | Main loop, shared evaluation engine, four-channel sequencer |
| 4 | Fractional symbol artwork, type, effect sprites, embossed cores, tall dragon, eyelids |
| 5 / 6 / 7 | Cabinet, title, award portrait |
| 8 / 9 / 10 | Save journal, menus and HUD, reel and feature choreography |
| 11 / 12 | Junction art, awards and progress |
| 13 / 14 / 15 | Overdrive rules, flame trails and ignition, branching Voyage and Blackhorn |
| 16–19 | Transformed cabinet, atlas, rival and Nova plates |
| 20 / 21 / 22 | Relics and rank lettering, receipts and history, jukebox |
| 23–31 | Unassigned banks in the 512 KiB cartridge |

GBDK handles banked calls. Only fixed code manually selects graphics banks. CGB double speed is enabled at boot. The program uses fixed-size buffers, no heap and no time-dependent draw inside a cycle. A title press supplies timing entropy for a fresh profile. The generator state then belongs exclusively to the math engine.

The signed background addressing mode maps indices 0–127 to 0x9000 and 128–255 to 0x8800. In cabinet mode bank 0 reserves the low 64 slots for the 59 unique cabinet patterns, 64–141 for feature tiles, 142–191 for facial expressions and 192–255 for letters. Bank 1 holds 216 symbol tiles and 40 large-digit tiles. Three poses per icon move the artwork by −3, 0 and +3 pixels. The compositor shifts whole tile rows for the coarse position. Each reel runs a separate integer phase and injects the three resolved symbols bottom first. Fractional poses are quantized, so apparent motion steps need not be identical at constant speed. The five brake curves approach a common seam from below, overshoot by three pixels and settle. Sound and particles read animation state and have no access to the engine's next draw.

Maps occupy 0xD000–0xD23F and 0xD240–0xD47F. Both transfer at VBlank. The generated artwork files are multiples of 16 bytes and start at aligned bank addresses, checked by the release tests. The LCD stays on for scene swaps. A dark palette covers background replacement. Large loads use at most 88 blocks per VBlank, then restore foreground colors. Portraits use both banks, sharing the resident small and large numerals. Rank banners reuse bank 1 slots 156–191 in the two award portraits. Atlas screens use slots 0–47 in bank 1 for twelve relics. Returning to the cabinet reloads fractional phases before play. The score continues between transfers. No scanline scrolling is needed. Sparse sprites carry hit brackets, steam, embers and showers. Objects beyond the hardware line limit can drop out, so all payout numbers and playable elements stay on the background.

## Save journal

The 199-byte schema 2 profile preserves the entire 123-byte schema 1 prefix, starting with the live 72-byte engine, wallet, settings, records and original journey. The appended fields hold mode, Drive, last spin, counters, four trophies, route equipment, combat and legacy flags. See `src/game.h`. The reader verifies older 129-byte records over their original byte range, clears their two checksum bytes from the new fields and retains the goal of any active station. Imported spins show totals only. The next save writes the larger format.

Each schema 2 record is 205 bytes with seal, version, 16-bit sequence and CRC-16/CCITT-FALSE (initial 0xFFFF, polynomial 0x1021) over version, sequence and payload. The mirrors begin at SRAM offsets 0 and 4096. The writer clears the other seal, writes the payload with checksum, then seals that copy with 0xA9. Only then does it replace the prior record. The reader checks both, preferring newer valid generations using unsigned half-range comparison, including rollover. With neither valid it starts a new profile.

The paid-start transaction records the debit, RNG, meters and scored landing together. Each subsequent resolved phase checkpoints before presentation. At the crate choice the shuffled values already exist in SRAM. Choosing one and entering DONE shares the settlement transaction with the credit, badge, counter and route changes. A shutdown before that commit may repeat a prompt or visual sequence. A committed award cannot be applied again by the normal path. Saved outcomes resume logically from the last checkpoint. Particle positions, pre-fall art, exact audio ticks and highlighted menu rows are transient. As with any two-copy scheme, simultaneous damage to both copies can destroy progress.


Voyage decisions and each duel move also checkpoint. A finished station can resume at its result screen. A duel reopens at the saved hull, heat, round index, route and enemy health. The move cursor is presentation state. The last eight-bit turn index can wrap harmlessly because the eight-entry sequence divides 256. No RNG bytes are drawn during combat.
