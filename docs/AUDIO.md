# Sound and controls research

## Hardware

The [Pan Docs register map](https://github.com/gbdev/pandocs/blob/master/src/Audio_Registers.md) gives us two pulse generators, 32 four-bit waveform samples and one noise generator. A reel lock can hit with a burst of filtered-sounding noise and a short pitched body at the same instant. Reserve pulse 1 and noise for those effects when needed. Let the lead and bass continue on pulse 2 and wave through the interruption.

The [APU details](https://github.com/gbdev/pandocs/blob/master/src/Audio_details.md) explain why changing panning or toggling converters can pop. Leave every channel routed to both sides for mono compatibility. Load wave memory before activating channel 3. Use envelopes for release, and retrigger pulse and noise with a silent envelope when muting. Hardware envelopes tick at 64 Hz in either CPU speed, while the score can advance once per display frame. Keep deterministic playback separate from gameplay randomness. The display loop needs to run the player even when waiting for input.

Both prior projects schedule APU writes in C. Degen Dungeon embeds the player in a GB Studio engine plugin. Tidal Redline uses a native GBDK bank for its player and checks the PCM output in PyBoy. Follow the native approach for control of cue timing and measure output with all combinations of music and effects. The sources and compositions here are independent of both games.

## Handheld interaction

The [joypad circuit](https://github.com/gbdev/pandocs/blob/master/src/Joypad_Input.md) multiplexes the action and direction groups. Use [GBDK joypad()](https://gbdk.org/docs/api/gb_8h.html) once per update, dispatch the new button edges and consume each action on its original screen. The previous games use A to commit and B to back out. A press that finishes a count should never buy a new spin too. Keep navigation single-handed where possible. Avoid timed inputs and chords. A changing label beside a familiar button makes a better prompt than a legend that competes with the cabinet.

- [Independent mutes](https://gameaccessibilityguidelines.com/provide-separate-volume-controls-or-mutes-for-effects-speech-and-background-music/) let players retain reel feedback while turning off the score, or listen to the score in isolation.
- [Visual equivalents for audio](https://gameaccessibilityguidelines.com/ensure-no-essential-information-is-conveyed-by-sounds-alone/) let someone play in a noisy space or with both mutes enabled. Show remaining spins and multiplier numerically.
- [Shape alongside colour](https://gameaccessibilityguidelines.com/ensure-no-essential-information-is-conveyed-by-a-fixed-colour-alone/) helps distinguish wins, special symbols and the current menu selection. Under reduced motion, retain a static pointer, outline or text mark. Check a native-sized grayscale frame.

Reserve the major cadence for a material positive result. A reel can make the same mechanical sound on every stop. Avoid a reward jingle for merely returning part of the stake.

## Cinder Comet score

The E – B – D – B – G whistle appears in several forms. At the platform, it jumps a fifth and falls away into a short echo. On the night run, the wheel sound fills the empty beats between fragments. In the sky, a faster line turns the fall into a dance. A jackpot raises G to G♯ and resolves in E major. The original score, 32-sample bass waveform, rhythm tables and 25 effect sequences live together in [audio.c](../src/audio.c).

| Cue | Timing | Duration before altered accompaniment | Role |
|---|---|---|---|
| Platform Steam | 8 × 16 steps, 9 frames | 19.3 s | Opening whistle |
| Night Freight | 24 × 16, 11/7 alternating | 57.9 s | Cabinet shuffle with a quiet bridge |
| Over the Clouds | 8 × 16, 8/6 alternating | 15.0 s | Free play |
| Couplers | 8 × 16, 8 frames | 17.1 s | Hold and respin |
| Constellations | 8 × 12, 11 frames | 17.7 s | Choice music box |
| Crown of Sparks | 8 × 16, 6 frames | 12.9 s | Jackpot brass |
| Red Wind | 8 × 12, 8 frames | 12.9 s | Voyage gallop |
| Hot Rails | 12 × 16, 7/5 alternating | 19.3 s | Overdrive |
| Iron Fangs | 12 × 14, 7 frames | 19.7 s | Rival locomotive duel |
| Star Dragon | 12 × 12, 8 frames | 19.3 s | Secret jackpot |

Durations assume a call to the player every 1/59.73 second. A paused game loop also pauses score advancement, though the APU envelopes keep running. Each alternate pass raises the accompaniment to adjacent chord tones. The lead vibrato changes the pitch register without retriggering the envelope. A spin starts with a low lever sound, followed by a noise sequence accelerating into a wheel rhythm. The stops play E, G, A, B, D. A start cue has a timeout if no stop arrives. An active fanfare takes priority over count-up ticks.

### New music and sound in 1.1

Hot Rails uses a repeating 3+3+2 accent across the bass while the whistle races up an octave. In Iron Fangs, two engines trade phrases in 7/8. The rival answers with a lower register and a 50% pulse against the first engine's narrower 25% pulse. Star Dragon puts a bright, quiet arpeggio above the tune. Its upper echoes stay on the lead channel so the player can still hear them when the jackpot drum roll takes over the other pulse.

| Win rank | Starting multiple | Sound | Length in updates |
|---|---:|---|---:|
| Big | 10× | Whistle call and answer | 42 |
| Mega | 25× | Three brass notes and a high response | 56 |
| Inferno | 50× | Low ignition with three rising rolls | 68 |
| Supernova | 100× | Leaping octaves, a pause and a sustained high note | 82 |

The dragon yawns in a descending growl. Its fire starts low and opens into a bright burst of noise. Collected scales climb up to eight notes of E minor pentatonic. The relic cue alternates two pulse widths to make a pair of answering chimes. None of these cues consume gameplay random numbers.

### Jukebox

Press Start on the cabinet, then choose Jukebox. Left and Up go back one track, Right and Down advance one. A pauses or resumes the selected cue. B or Start returns to the menu. If music was off when the jukebox opened, the first record waits for A. Leaving restores the saved settings.

The four pairs of bars mirror note attacks from the two pulses, wave bass and noise channel. Each voice supplies a level when it starts a note. The bars decay between attacks. Low motion freezes the display, and low flash slows the bars and disables the moving highlight. The record rim uses 16 objects, with 24 more for the meters. The busiest scanline contains eight meter tiles and two rim tiles.

The jukebox can request any of the ten IDs in `audio.h`. `audio_title(song, dest)` copies up to 15 characters and a terminator into WRAM. This keeps pointers into the audio bank out of the menu code. Calling `audio_music` with the current ID leaves playback uninterrupted.

### Recordings

Run `make audio` first. The sampler emits a four-bar excerpt per track by default. Use `--full` for two complete passes of each track. Both recordings use the cartridge's own player through PyBoy with a DC filter, common gain and edge fades.

```sh
python3 tools/score_sample.py
python3 tools/score_sample.py --full build/audio_probe.gbc build/album.wav
```

## Audio regression

Build a separate color cartridge with the same audio source and a small command mailbox in WRAM. Run the following from the repository root with GBDK, PyBoy and NumPy installed.

```sh
mkdir -p build
lcc -Wm-yC -Wm-yo32 -Wl-yt0x1B -Wm-ya1 -Isrc -o build/audio_probe.gbc src/audio.c tests/audio_probe.c
python3 tests/test_audio.py build/audio_probe.gbc
```

The probe exercises both passes of each cue and the loop point. It checks both outputs for signal, compares openings, verifies the title buffers, checks isolated effects for release into silence, measures the five stop pitches from emulator PCM and exercises muting and overlapping calls. It also verifies the four fanfares increase in duration and that counting ticks leave the Supernova tail audible. The mailbox belongs exclusively to this diagnostic cartridge.

In an isolated double-speed PyBoy run of version 1.1, the largest observed divider delta including command dispatch was 24 increments. At 256 CPU clocks per increment this corresponds to roughly 4.4% of a frame, with quantization of one divider increment. The probe uses an eight-bit counter and assumes less than 65,536 CPU clocks per call. This is a sampled measurement with no rendering load. Emulator signal tests cannot judge speaker tone or listening fatigue. Check the small speaker and headphones independently on a physical device.
