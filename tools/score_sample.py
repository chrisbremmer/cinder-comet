"""Record Cinder Comet's ten original themes directly from the diagnostic ROM.

Default output is a short suite. --full includes both passes of every track.
PyBoy emits PCM with a DC offset. Remove the offset with a simple high-pass,
then use one gain for all tracks and a short fade at each boundary.
"""
import argparse
from io import BytesIO
from pathlib import Path
import wave

import numpy as np
from pyboy import PyBoy

# (song, frames per measure, measures). Start on the platform, venture
# into the mountains and finish with the two jackpot themes.
ORDER = (
    (0, 144, 8), (1, 144, 24), (6, 96, 8), (4, 132, 8), (2, 112, 8),
    (3, 128, 8), (7, 96, 12), (8, 98, 12), (5, 96, 8), (9, 96, 12),
)


def write(track, samples):
    pcm = np.concatenate(samples).astype(np.float64)
    # Digital high-pass, single pole near 22 Hz at 48 kHz.
    y = np.empty_like(pcm)
    y[0] = 0.
    for k in range(1, len(y)):
        y[k] = 0.997 * (y[k-1] + pcm[k] - pcm[k-1])
    y[:500] *= np.linspace(0, 1, 500)
    y[-24000:] *= np.linspace(1, 0, 24000)
    assert np.abs(y).max() < 27
    track.writeframes((y * 1200).astype('<i2').tobytes())
    track.writeframes(bytes(track.getframerate() // 2))


def record(gb, track, full):
    gb.set_emulation_speed(0)
    gb.tick(150, False, True)
    assert gb.memory[0xc803] == 0xa7 and gb.memory[0xc806] == len(ORDER)
    track.setnchannels(1)
    track.setsampwidth(2)
    track.setframerate(gb.sound.sample_rate)
    for song, length, bars in ORDER:
        gb.memory[0xc801] = song
        gb.memory[0xc800] = 5
        gb.tick(1, False, True)
        title = bytes(gb.memory[0xc810:0xc820]).split(b'\0')[0].decode('ascii')
        print(f'{track.getnframes()/gb.sound.sample_rate:7.2f}s  {title}')
        gb.memory[0xc800] = 2
        passage = []
        for _ in range(length * (bars * 2 if full else 4)):
            gb.tick(1, False, True)
            passage.append(gb.sound.ndarray[:, 0].copy())
        write(track, passage)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('rom', nargs='?', type=Path, default=Path('build/audio_probe.gbc'))
    parser.add_argument('out', nargs='?', type=Path, default=Path('build/score.wav'))
    parser.add_argument('--full', action='store_true')
    args = parser.parse_args()
    gb = PyBoy(BytesIO(args.rom.read_bytes()), window='null', sound_emulated=True)
    try:
        with wave.open(str(args.out), 'wb') as track:
            record(gb, track, args.full)
    finally:
        gb.stop(save=False)
