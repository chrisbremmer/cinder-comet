"""Verify both sound switches across a cold boot on a built release cartridge."""
from pathlib import Path
from tempfile import TemporaryDirectory
from shutil import copyfile
import sys
import numpy as np
from pyboy import PyBoy

def listen(gb, frames):
    frames_pcm = []
    for _ in range(frames):
        gb.tick(1, True, True)
        frames_pcm.append(gb.sound.ndarray[:, 0].copy())
    return np.concatenate(frames_pcm)

def key(gb, name, frames=14):
    gb.button(name, delay=3)
    return listen(gb, frames)

def launch(path):
    gb = PyBoy(str(path), window='null', sound_emulated=True)
    gb.set_emulation_speed(0)
    gb.tick(180, True, True)
    return gb

def run(path):
    # Title and cabinet. Mute the music and listen for isolated menu effects.
    first = launch(path)
    try:
        assert listen(first, 130).std() > 0.5
        key(first, 'a', 45)
        assert listen(first, 160).std() > 0.5
        key(first, 'select', 30)
        key(first, 'a', 60)
        assert listen(first, 90).std() == 0
        assert key(first, 'down').std() > 0.1
        key(first, 'a', 40)
        assert key(first, 'up').std() == 0
        key(first, 'b', 75)
    finally:
        first.stop(save=True)

    silent = launch(path)
    try:
        assert listen(silent, 180).std() == 0
        assert key(silent, 'a', 75).std() == 0
        assert key(silent, 'a', 240).std() == 0
    finally:
        silent.stop(save=False)

    # Reopen the saved mute state and test effects, then a spin without music.
    last = launch(path)
    try:
        key(last, 'a', 65)
        key(last, 'select', 30)
        key(last, 'down')
        assert key(last, 'a', 50).std() > 0.1
        assert listen(last, 55).std() == 0
        key(last, 'b', 45)
        assert key(last, 'a', 75).std() > 0.6
    finally:
        last.stop(save=False)
    print('PASS title, cabinet, independent sound switches and silent cold boot')

if __name__ == '__main__':
    source = Path(sys.argv[1]) if len(sys.argv) > 1 else Path('dist/cinder-comet.gbc')
    with TemporaryDirectory() as tmp:
        path = Path(tmp) / 'game.gbc'
        copyfile(source, path)
        run(path)
