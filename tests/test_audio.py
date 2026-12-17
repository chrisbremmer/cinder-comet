"""Measure the compiled sound driver in isolation. No hooks in release code."""
from pathlib import Path
from io import BytesIO
from hashlib import sha256
import sys
import numpy as np
from pyboy import PyBoy

# Phrases per theme, length of a phrase in frames before swing.
LOOPS = (8 * 144, 24 * 144, 8 * 112, 8 * 128, 8 * 132, 8 * 96, 8 * 96,
         12 * 96, 12 * 98, 12 * 96)
NAMES = ('PLATFORM STEAM', 'NIGHT FREIGHT', 'OVER THE CLOUDS', 'COUPLERS',
         'CONSTELLATIONS', 'CROWN OF SPARKS', 'RED WIND', 'HOT RAILS',
         'IRON FANGS', 'STAR DRAGON')
MIX, MUSIC, FX, CLEAR, TITLE = range(1, 6)

def render(frames):
    samples = []
    for _ in range(frames):
        gb.tick(1, False, True)
        samples.append(gb.sound.ndarray.copy())
    return np.concatenate(samples)

def send(cmd, value=0, step=0):
    gb.memory[0xc801] = value
    gb.memory[0xc802] = step
    gb.memory[0xc800] = cmd
    gb.tick(1, False, True)
    assert gb.memory[0xc800] == 0

def run():
    gb.set_emulation_speed(0)
    gb.tick(150, False, True)
    assert gb.memory[0xc803] == 0xa7 and gb.memory[0xff4d] & 128
    songs, effects = gb.memory[0xc806], gb.memory[0xc807]
    assert songs == len(LOOPS) == len(NAMES) and effects == 25
    for index, name in enumerate(NAMES + ('',)):
        send(TITLE, index)
        field = bytes(gb.memory[0xc810:0xc821])
        assert field[:len(name)+1] == name.encode('ascii') + b'\0', index
        assert field[16] == 0xa5, 'jukebox title overrun'
    send(CLEAR)
    send(MIX, 1, 0)
    initials = set()
    for track in range(songs):
        send(MUSIC, track)
        # Exercise both voicings, plus the wrap to the original.
        pcm = render(2 * LOOPS[track] + 32)
        rms = pcm.std(0)
        assert min(rms) > 0.8 and max(rms) < 30
        assert np.array_equal(pcm[:, 0], pcm[:, 1])
        full = len(pcm) // gb.sound.sample_rate * gb.sound.sample_rate
        windows = pcm[:full, 0].reshape(-1, gb.sound.sample_rate)
        assert windows.std(1).min() > 0.1, track
        initials.add(sha256(pcm[:32000].tobytes()).digest())
        print(NAMES[track], 'AC RMS', round(rms[0], 2), 'peak', pcm.max())
    assert len(initials) == songs
    send(MIX, 0, 0)
    for event in range(effects):
        send(FX, event)
        assert render(5).std() == 0
    send(MIX, 0, 1)
    ranks = {}
    for event in range(effects):
        send(FX, event)
        signal = render(12)
        assert signal.std() > 0.1, (event, signal.std())
        tail = render(130)
        if event in (14, 18, 19, 20):
            # Compare the decays of the four ranks. The upper ranks should
            # build in length and retain their accents through the count.
            ranks[event] = np.flatnonzero(tail[:,0])[-1] / gb.sound.sample_rate
        assert render(4).std() == 0, event
    assert ranks[14] < ranks[18] < ranks[19] < ranks[20], ranks
    send(FX, 20)
    for tick in range(18):
        send(FX, 12, tick)
        render(3)
    assert render(12).std() > 0.5, 'coin tick cut the Supernova tail'
    render(50)

    # On hardware the low period register is write-only, so use PCM to
    # confirm the five distinct notes by matching expected fundamentals.
    for reel, semitone in enumerate((0, 3, 5, 7, 10)):
        send(FX, 4, reel)
        pcm = render(8)[:,0].astype(float)
        steady = pcm[1800:3600]
        bins = np.fft.rfftfreq(16384, 1 / gb.sound.sample_rate)
        spectrum = np.abs(np.fft.rfft(steady - steady.mean(), 16384))
        wanted = 164.814 * 2 ** (semitone / 12)
        got = bins[spectrum.argmax()]
        assert abs(got - wanted) < 20, (reel, wanted, got)
    print('Isolated effects tested', effects, 'including all five reel pitches and four ranks')
    send(MIX, 1, 1)
    for event in range(effects):
        send(FX, event, 255)
        render(13)
    send(MIX, 0, 0)
    assert render(120).std() == 0
    peak = gb.memory[0xc805]
    print('Largest DIV delta including mailbox dispatch', peak)
    assert peak < 40

if __name__ == '__main__':
    rom = Path(sys.argv[1]) if len(sys.argv) > 1 else Path('build/audio_probe.gbc')
    gb = PyBoy(BytesIO(rom.read_bytes()), window='null', sound_emulated=True)
    try:
        run()
    finally:
        gb.stop(save=False)
