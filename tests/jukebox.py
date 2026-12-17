"""Exercise Jukebox through ordinary buttons on the release cartridge."""
from io import BytesIO
from pathlib import Path
import sys
import numpy as np
from pyboy import PyBoy

CUES = ('PLATFORM STEAM', 'NIGHT FREIGHT', 'OVER THE CLOUDS', 'COUPLERS',
        'CONSTELLATIONS', 'CROWN OF SPARKS', 'RED WIND', 'HOT RAILS',
        'IRON FANGS', 'STAR DRAGON')

def advance(gb, frames):
    out = []
    for _ in range(frames):
        gb.tick(1, True, True)
        out.append(gb.sound.ndarray[:, 0].copy())
    return np.concatenate(out).std()

def press(gb, key, frames=15):
    gb.button(key, delay=3)
    advance(gb, frames)

def label(gb):
    data = bytes(gb.memory[0xd000+32*11+2:0xd000+32*11+17])
    return ''.join(chr((n-160)&255) for n in data).strip()

def check(rom, quiet=False, grabs=None):
    gb = PyBoy(BytesIO(rom.read_bytes()), window='null', sound_emulated=True)
    try:
        gb.set_emulation_speed(0)
        gb.tick(160, True, True)
        press(gb, 'a', 40)
        if quiet:
            press(gb, 'select', 45)
            # Mute music, turn on both low-motion and low-flash.
            for k in ('a','down','down','down','a','down','a'):
                press(gb,k)
            press(gb, 'b', 45)
        press(gb, 'start', 30)
        for _ in range(4):
            press(gb,'down')
        press(gb,'a',50)
        if quiet:
            assert advance(gb,70) == 0
            press(gb,'a')
        for index,title in enumerate(CUES):
            assert label(gb) == title, (index,label(gb))
            before = gb.screen.ndarray[40:80].copy()
            rms = advance(gb,83)
            assert rms > .25,(index,rms)
            if grabs and not quiet:
                gb.screen.image.save(grabs/f'jukebox-{index}.png')
            same = np.array_equal(gb.screen.ndarray[40:80],before)
            if quiet:
                assert same
            elif index not in (0,5):
                assert not same
            press(gb,'right')
        assert label(gb) == CUES[0]
        press(gb,'left')
        assert label(gb) == CUES[-1]
        press(gb,'a')
        if grabs and not quiet:
            gb.screen.image.save(grabs/'jukebox-pause.png')
        still = gb.screen.ndarray.copy()
        assert advance(gb,130) == 0
        assert np.array_equal(gb.screen.ndarray,still)
        press(gb,'up')
        assert label(gb) == CUES[-2] and advance(gb,90) == 0
        press(gb,'a')
        assert advance(gb,120) > .5
        press(gb,'b',35)
        press(gb,'b',45)
        restored = advance(gb,130)
        assert (restored == 0 if quiet else restored > .5), restored
        print('PASS Jukebox, ten songs, wrapping, pause, return. Reduced settings:',quiet)
    finally:
        gb.stop(save=False)

if __name__=='__main__':
    path = Path(sys.argv[1]) if len(sys.argv)>1 else Path('dist/cinder-comet.gbc')
    captures = Path(sys.argv[2]) if len(sys.argv)>2 else None
    for muted in (False,True):
        check(path,muted,captures)
