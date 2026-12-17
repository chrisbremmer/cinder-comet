"""Capture native gameplay, including audio, with PyBoy and FFmpeg.

Only button input is sent. A fresh in-memory cartridge protects existing saves.
The default button sequence is a selected demonstration of both branches.
Use --buttons 90:a 150:a 320:start for an alternate route. Event and screenshot
times are relative to the end of the boot allowance, in video frames.
"""
from io import BytesIO
from pathlib import Path
from tempfile import TemporaryDirectory
from subprocess import Popen, PIPE, run
from argparse import ArgumentParser
from fractions import Fraction
import numpy as np
from pyboy import PyBoy

# Recorded with PyBoy 2.7 on ROM sha256 fa8b813b106eef173a4a8a0bab0ebf0412d74a1f73c87e5cd6c054f99b2298bb
SHOWCASE = '''
    164:a 224:a 329:a 433:a 537:a 679:right 745:a
    1492:left 1532:a 1761:a 1866:a 1971:a 2076:a 2284:a
'''.split()
RATE = Fraction(4194304, 70224)
FFMPEG = ['ffmpeg', '-nostdin', '-v', 'error', '-y']

def capture(args):
    buttons = {}
    for press in args.buttons:
        when, name = press.split(':')
        buttons.setdefault(int(when), []).append(name)
    args.output.parent.mkdir(exist_ok=True, parents=True)
    gb = PyBoy(BytesIO(args.rom.read_bytes()), window='null', sound_emulated=True)
    samples = []
    try:
        gb.set_emulation_speed(0)
        gb.tick(args.boot, True, True)
        with TemporaryDirectory(dir=args.output.parent) as tmp:
            raw = Path(tmp) / 'picture.mp4'
            with Popen(FFMPEG + [
                '-f','rawvideo','-s','160x144','-pixel_format','rgba',
                '-framerate',str(RATE),'-i','pipe:0',
                '-vf','scale=640:576:flags=neighbor,setsar=1,format=yuv420p',
                '-codec:v','libx264','-preset','veryfast','-crf','12',str(raw)
            ],stdin=PIPE) as proc:
                for frame in range(args.frames):
                    for name in buttons.get(frame, ()):
                        gb.button(name, delay=3)
                    gb.tick(1, True, True)
                    proc.stdin.write(gb.screen.ndarray.tobytes())
                    samples.append(gb.sound.ndarray[:,0].copy())
                    if frame in args.grab:
                        name = f'{args.output.stem}-{frame:04d}.png'
                        gb.screen.image.save(args.output.with_name(name))
            if proc.returncode:
                raise RuntimeError('FFmpeg could not encode the picture')
            # PyBoy returns integer samples per frame at an approximate rate.
            # Derive the stream rate from measured sample count to avoid drift.
            signal = np.concatenate(samples)
            assert signal.std() > 0.6, 'No audible PCM signal. Check sound settings.'
            source_rate = round(len(signal) * RATE / args.frames)
            fade = max(0., args.frames/float(RATE) - 0.35)
            run(FFMPEG + [
                '-i',str(raw),'-f','s16le','-ar',str(source_rate),'-ac','1',
                '-i','pipe:0','-af',
                f'highpass=f=22:p=1,volume=1.95,afade=t=out:st={fade:.3f}:d=0.35',
                '-codec:v','copy','-codec:a','aac','-ar','48000','-b:a','160k',
                '-movflags','+faststart',str(args.output)
            ],input=(signal.astype('<i2')*512).tobytes(),check=True)
            print(f'{args.frames} frames, {len(signal)} samples, {args.output}')
    finally:
        gb.stop(save=False)

if __name__ == '__main__':
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('--rom',type=Path,default=Path('dist/cinder-comet.gbc'))
    parser.add_argument('--output',type=Path,default=Path('build/cinder-comet.mp4'))
    parser.add_argument('--boot',type=int,default=78)
    parser.add_argument('--frames',type=int,default=3258)
    parser.add_argument('--buttons',nargs='*',default=SHOWCASE)
    parser.add_argument('--grab',type=int,nargs='*',default=[])
    capture(parser.parse_args())
