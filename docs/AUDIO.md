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
