# Verification log

## Release 1.1.0

The 524,288-byte [release ROM](dist/cinder-comet.gbc) has SHA-256 `533498933733c514354d2e6c8b78d376a3baf4cacf29e605be076b1aaaba2381`. The Chromatic plugin validated its header, logo, size, CGB-only flag and MBC5 RAM battery configuration. The independent cartridge test also verified the global checksum, GDMA alignment and memory limits. A clean source archive, regeneration of both sets of masters and a forced rebuild reproduced all bytes. SDCC issued optimizer diagnostic 110 for conditional arithmetic. The link succeeded.

Run `make check` to compile the ROM, stand-alone sound and stress ROMs, and execute these cases. Tests use isolated memory or temporary saves. The migration test also loads the actual earlier ROM when the v1.0.0 tag is present.

| Test | Result on the shipping candidate |
|---|---|
| Math | Host simulations use the cartridge rules. [Overdrive](docs/drive-simulation.txt) added two 20-million-start policies at stake one. The additional host suite checked 100,000 expanded boards, 400,000 mixed-stake starts, 682,095 step replays, the jackpot boundary and all ordered stake switches. Classic engine sources are unchanged since v1.0.0. |
| ROM replay | 18 Classic cases compared the evaluator and cartridge phase by phase, including normal, Quick and Turbo. Receipts reconciled with gross. Nine Overdrive vectors checked carry, partial return, Nova and cold reboots during ignition, roll, expansion and fall. A separate run filled the meter from zero after 79 paid starts. |
| Controller play | 106 paid starts, nine guide pages, the 100-spin badge and Frost. Three journeys with 72 starts exercised six branches, all twelve relics, a reboot at a station, a reboot in a duel, and both Rose and Jade. |
| Power loss model | All 413 byte cuts across two mirrored 205-byte writes restored the expected journal. Corruption, invalid fields, sequence rollover, pending GRAND migration, mixed-version generations and original v1.0.0 Classic and Voyage saves passed. |
| Graphics | 4,706 native tile comparisons across five scenarios covering all four win ranks, ten expression strips, both jackpot plates and the collection. No post-boot white frames were detected. Dark transitions lasted 3–10 emulator frames. |
| Audio | Ten looping themes, 25 effects, five stop pitches, four fanfares, overlaps and silent boot. Jukebox wrap, pause and return passed with normal and reduced settings. |
| Timing | The stress ROM updated 600/600 frames. The active jackpot loops delivered 107/107 Mini, 125/125 Minor, 143/143 Major and 161/161 Grand updates in PyBoy. These intervals exclude loading and saving. |

### Reproduce the Overdrive media

Use the same Python environment as the game tests and install FFmpeg with H.264 and AAC support. The 5,308-frame Voyage recording starts cold, uses controller presses and reaches the summit after 28 paid spins. The 1,984-frame QA replay uses seed `0x822607f2` and 39 starting scales. The test label lies outside the 160 × 144 picture. This selected event illustrates a rare result. Gameplay inputs cannot set a seed or add scales. The gallery uses the same test start for its final row, spin excerpt and receipt.

```sh
make check
python3 tools/voyage_demo.py build/Cinder-Comet-Voyage.mp4
python3 tools/gallery.py
python3 tools/record.py --qa-overdrive --output build/Cinder-Comet-Overdrive-QA.mp4
python3 tools/score_sample.py build/audio_probe.gbc build/suite.wav
python3 tools/score_sample.py --full build/audio_probe.gbc build/album.wav
```

Use the [v1.0.0 source tree](https://github.com/chrisbremmer/cinder-comet/tree/v1.0.0) for historical capture instructions below.

## Original native video experiment

Run `make bench`. On PyBoy 2.7 the compiled 256 KiB CGB test cartridge updated exactly once in each of 600 measured frames after 150 warmup frames. Five reels moved at separate 4–8 px rates, 32 sprites animated, and the gameplay song advanced. The sampled post-transfer LY was 145 in this emulator. Treat that as a regression marker, not a cycle measurement. GDMA stalls may be modeled differently on hardware. The nominal copy alone takes about five scanlines. Actual timing and appearance on a Chromatic remain untested.

## Release 1.0.0

The [original cartridge](https://github.com/chrisbremmer/cinder-comet/blob/v1.0.0/dist/cinder-comet.gbc) is archived. It is 262,144 bytes with SHA-256 `fa8b813b106eef173a4a8a0bab0ebf0412d74a1f73c87e5cd6c054f99b2298bb`. A clean archive of the source, including regeneration of all eight indexed masters, produced exactly the same bytes. Both cartridge checksums, the CGB-only flag, RAM size code and MBC type passed. The Binjgb preview served an identical file. SDCC issued optimizer diagnostic 110 on several conditional arithmetic expressions. No bank overflow or link error occurred.

### Automated tests

Use `make check` from the repository root. Tests that interact with persistent state use memory buffers or temporary copies. Keep the generated .noi beside its matching cartridge. Build with the [documented toolchain](README.md#build-and-preview) before running standalone scripts.

| Test | Observed behavior |
|---|---|
| Host C engine and Python enumeration | 163,840 path tests and all 32,767 nonempty clear masks passed. Ten replay vectors and 300,000 paid cycles covered 467,874 deterministic restores. Synthetic upper bound reached 130,200 credits. |
| Shared engine simulation | Eight paired scenarios of 20 million paid cycles each. See [the raw output](docs/simulation.txt) and [model assumptions](MATH.md). Classic gross return was 101.85% with Sky Ride and 104.59% with Freight. |
| Independent cross-check | `make reference` samples 20 million base and 20 million free boards using different code and a different generator. The reference return uses these samples for dependent falls. |
| ROM versus host | 16 emulator replays agree phase by phase, including all four jackpot levels, normal and fast, stakes 1 and 10, retrigger, balance cap and free refill. Reboot points include the fork, a free roll, a hold, a sealed crate and post-settlement. |
| Save fault injection | 261 cut points modeled across a two-copy award write. Single-copy bit flips, unsupported version, invalid stake and phase, both damaged, sequence wrap and both newest-slot orders passed. |
| Release pilot | A separate controller-only pilot plays 106 paid starts, verifies nine-frame staggered reel stops, opens seven help pages and records, toggles persisted switches and unlocks Frost. A second path resumes Voyage, uses three charms, reaches all three stations and verifies Rose after reboot. |
| APU | The isolated sound cartridge checks both accompaniment passes, 18 effects, the five stop pitches and four channel output. The full cartridge confirms independent settings and a silent cold boot. [Audio analysis](docs/AUDIO.md) documents measurement limits. |
| Graphics | Read back 1,814 tile patterns on the two bonus paths. The opening icons, junction and full-height dragon had zero color differences. The title allows animated stars and the crate allows active lighting. No full white frames on either tested path. Dark changes of scene took five to nine emulator frames. |
| Active award loop | Full-rate samples were 107/107 Mini, 125/125 Minor, 143/143 Major and 161/161 Grand, excluding scene loads. These are PyBoy frame counts on this build. Saving and screen swaps can add frames elsewhere. |

### Reproduce a sequence

The release ROM has no development menu or force-win shortcuts. The default `make replay` builds a separate fixed-seed development ROM. With a fresh save, Classic reaches Ticket Junction on the first spin. The following vectors are for stake 1, fresh meters and the left crate where applicable.

| Seed | Choice | Gross |
|---|---|---:|
| 0x1a24d3b5 | Miss | 0 |
| 0x767a5629 | Tie | 1 |
| 0xf6149231 | Dragon on fall two | 5 |
| 0xdba10702 | Sky Ride with retrigger | 33 |
| 0xc5096fc6 | Freight Mini | 27 |
| 0x3b194c8e | Freight Minor | 36 |
| 0xa8635799 | Freight Major | 57 |
| 0x2ad5305c | Freight Grand | 104 |

The ROM trace, visual and timing tests set a seed with a debugger hook before the first draw. The gallery and recording instead use an ordinary button sequence selected to show both branches. The clip is a showcase, so its bonus spacing does not indicate typical frequency. The [capture script](tools/record.py) records fresh PyBoy frames and PCM, encodes H.264 and AAC with FFmpeg and compensates for the per-frame sample count. The 640 × 576 capture is 54.548 seconds with less than one millisecond of difference in track lengths. The WAV suite comes from the isolated audio ROM. It uses the same music source with gain, DC filtering and fades.

```sh
make
python3 tools/gallery.py
python3 tools/record.py
make audio
python3 tools/score_sample.py
```

### Device checks still open

The original version was flashed to a Chromatic. This new version has had emulator testing only. No physical power interruption was tested. On a future authorized hardware session, compare the ROM digest to the release. Check title startup, D-pad response, motion and borders under bright light, legibility of each core, simultaneous stop sounds, headphones and speaker. Confirm two separate cold boots preserve balance, paint and settings. Check recovery from the fork on a disposable test save. Preserve existing cartridge saves and do not perform a write without the owner's explicit instruction.
