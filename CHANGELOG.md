# Changes

## 1.1.0 · 2026-12-17 · Overdrive

- Separate Overdrive mode with a persistent 40-scale meter, five walking wild reels, carried multiplier, transformed cabinet and a seventh-fall Nova jackpot
- Six branching destinations, twelve relics and a resumable turn-based duel with Blackhorn
- Dragon gaze, yawn, sleep, grin, fire trail, win ranks, animated counts, brighter lettering and final bursts
- Ten playable tracks, 25 effects, a jukebox with four channel meters and pause
- Last spin receipt on B, four recent jackpots, cascade records, nine guide pages, Night and Jade paint
- Full, Quick and Turbo speed with a settlement guard against carrying a skip into a purchase
- 512 KiB CGB-only MBC5 cartridge. Mirrored schema 2 migrates intact schema 1 progress. Older builds cannot read the new saves.
- Verified with PyBoy, a separate Binjgb preview and a clean rebuild. This release awaits physical device testing.

## 1.0.0 · 2026-12-17

First public cartridge release. Classic and the three-stop Voyage share a five-reel cabinet. Match a line, trigger as many as three falls, and watch the center column turn into a dragon. Tickets lead to Sky Ride or Night Freight. Freight includes a crate choice and four progressive jackpots.

- Seven original music cues, 18 effects and five pitched reel stops
- Eight badges, six souvenirs, two paint unlocks and a persistent record book
- Separate sound switches, quick spin, low motion and low flash
- Mirrored save format 1, automatic feature recovery and free refills
- CGB-only 256 KiB ROM with battery-backed 8 KiB SRAM
- Reproducible simulation, hardware stress scene, visual checks and input-only playthroughs

The award particle loop was optimized after an early build lost half the score updates. Dark DMA transfers replaced white changes of scene. The final build also preserves equipped paint on return from Ticket Junction.

Tested in PyBoy and opened in the Binjgb preview. The original cartridge was subsequently flashed at the owner’s request. Use a color-capable emulator with battery saves enabled for persistent play. A build of the native player on a different emulator may store its battery file differently.
