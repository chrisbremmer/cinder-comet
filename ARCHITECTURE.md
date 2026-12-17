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
| 13–15 | Unused space in the power-of-two 256 KiB cartridge |

GBDK handles banked calls. Only fixed code manually selects graphics banks. CGB double speed is enabled at boot. The program uses fixed-size buffers, no heap and no time-dependent draw inside a cycle. A title press supplies timing entropy for a fresh profile. The generator state then belongs exclusively to the math engine.

The signed background addressing mode maps indices 0–127 to 0x9000 and 128–255 to 0x8800. In cabinet mode bank 0 reserves the low 64 slots for the 59 unique cabinet patterns, 64–141 for feature tiles and 192–255 for letters. Bank 1 holds 216 symbol tiles and 40 large-digit tiles. Three poses per icon move the artwork by −3, 0 and +3 pixels. The compositor shifts whole tile rows for the coarse position. Each reel runs a separate integer phase and injects the three resolved symbols bottom first. Fractional poses are quantized, so apparent motion steps need not be identical at constant speed. The five brake curves approach a common seam from below, overshoot by three pixels and settle. Sound and particles read animation state and have no access to the engine's next draw.

Maps occupy 0xD000–0xD23F and 0xD240–0xD47F. Both transfer at VBlank. The generated artwork files are multiples of 16 bytes and start at aligned bank addresses, checked by the release tests. The LCD stays on for scene swaps. A dark palette covers background replacement. Large loads use at most 88 blocks per VBlank, then restore foreground colors. Portraits use both banks, sharing the resident small and large numerals. The score continues between transfers. No scanline scrolling is needed. Sparse sprites carry hit brackets, steam, embers and showers. Objects beyond the hardware line limit can drop out, so all payout numbers and playable elements stay on the background.

## Save journal

The 123-byte schema-v1 profile holds the live 72-byte engine, wallet, records, settings and trip state. See `src/game.h` and `src/engine.h`. Each record is 129 bytes with seal, version, 16-bit sequence and CRC-16/CCITT-FALSE (initial 0xFFFF, polynomial 0x1021) over version, sequence and payload. The mirrors begin at SRAM offsets 0 and 4096. The writer clears the other seal, writes the payload with checksum, then seals that copy with 0xA9. Only then does it replace the prior record. The reader checks both, preferring newer valid generations using unsigned half-range comparison, including rollover. With neither valid it starts a new profile.

The paid-start transaction records the debit, RNG, meters and scored landing together. Each subsequent resolved phase checkpoints before presentation. At the crate choice the shuffled values already exist in SRAM. Choosing one and entering DONE shares the settlement transaction with the credit, badge, counter and route changes. A shutdown before that commit may repeat a prompt or visual sequence. A committed award cannot be applied again by the normal path. Saved outcomes resume logically from the last checkpoint. Particle positions, pre-fall art, exact audio ticks and highlighted menu rows are transient. As with any two-copy scheme, simultaneous damage to both copies can destroy progress.
