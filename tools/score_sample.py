"""Record the seven Cinder Comet themes as a short mono WAV.

Use the sound-test cartridge, which contains the same songs and player as the
game. No additional synths or instruments. PyBoy produces integer samples with
a DC component, so apply a simple high-pass, a common gain and edge fades.
"""
from pathlib import Path
from io import BytesIO
import wave
import sys
import numpy as np
from pyboy import PyBoy

CARTRIDGE = Path(sys.argv[1]) if len(sys.argv)>1 else Path('build/audio_probe.gbc')
RECORDING = Path(sys.argv[2]) if len(sys.argv)>2 else Path('build/score.wav')

def write(samples, frequency):
    pcm = np.concatenate(samples).astype(np.float64)
    # Digital high-pass, single pole near 22 Hz at 48 kHz.
    y = np.empty_like(pcm)
    y[0] = 0.
    for k in range(1,len(y)):
        y[k] = 0.997 * (y[k-1] + pcm[k] - pcm[k-1])
    y[:500] *= np.linspace(0, 1, 500)
    y[-24000:] *= np.linspace(1, 0, 24000)
    assert np.abs(y).max() < 27
    track.writeframes((y * 1200).astype('<i2').tobytes())
    track.writeframes(bytes(frequency // 2))

gb = PyBoy(BytesIO(CARTRIDGE.read_bytes()),window='null',sound_emulated=True)
try:
    gb.set_emulation_speed(0)
    gb.tick(150,False,True)
    assert gb.memory[0xc803] == 0xa7
    with wave.open(str(RECORDING),'wb') as track:
        track.setnchannels(1)
        track.setsampwidth(2)
        track.setframerate(gb.sound.sample_rate)
        for song, measures in ((0,144), (1,144), (6,96), (4,132), (2,112), (3,128), (5,96)):
            print(round(track.getnframes()/gb.sound.sample_rate,2), 's song',song)
            gb.memory[0xc801] = song
            gb.memory[0xc800] = 2
            passage=[]
            for i in range(4*measures):
                gb.tick(1,False,True)
                passage.append(gb.sound.ndarray[:,0].copy())
            write(passage, gb.sound.sample_rate)
finally:
    gb.stop(save=False)
