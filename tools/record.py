"""Capture native gameplay, including audio, with PyBoy and FFmpeg.

A fresh memory-only cartridge protects existing saves. The original 1.0
showcase uses button inputs exclusively. For an alternate route, supply
--buttons 90:a 150:a 320:start. Times are frames after the boot allowance.

--qa-overdrive uses a 1.1 ROM with matching .noi symbols. The emulator starts
with a deliberately selected test seed and 39 of 40 scales. A permanent QA
label below the native picture identifies this as a staged regression case.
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
OVERDRIVE = '92:right 132:right 178:a 255:a'.split()
QA_TITLE = 'Cinder Comet 1.1 | Overdrive QA replay | Seed 822607F2 | 39/40 scales'


def qa_label(rom, symbol):
    """Print a diagnostic footer in the game's own 5×7 type, outside the LCD."""
    start = (symbol >> 16) * 0x4000 + (symbol & 0x3fff)
    text = 'QA REPLAY - START 39/40'
    panel = np.empty((16, 160, 4), dtype=np.uint8)
    panel[:] = (14, 34, 52, 255)
    panel[0] = (68, 106, 126, 255)
    for i, c in enumerate(text):
        x = (160 - (6*len(text)-1)) // 2 + 6*i
        tile = start + 16*(ord(c)-32)
        ink = (255, 209, 78, 255) if i < 9 else (188, 237, 249, 255)
        for row in range(7):
            mask = rom[tile + 2*row + 1]
            for col in range(5):
                if mask & (64 >> col):
                    panel[5+row, x+col] = ink
    return panel.tobytes()


class OverdriveReplay:
    """Seed only the initial conditions. The cartridge resolves all awards."""
    def __init__(self, path, rom):
        symbols = {row.split()[1][1:]: int(row.split()[2],16)
                   for row in path.with_suffix('.noi').read_text().splitlines()
                   if row.startswith('DEF _')}
        if 'drive_spin' not in symbols:
            raise ValueError('Use the 1.1 ROM and its matching symbol file')
        self.p = symbols['p']
        self.stage = symbols['stage']
        self.label = qa_label(rom, symbols['typeface'])
        self.primed = False
        self.started = False
        self.rest = 0

    def before(self, mem):
        if not self.primed:
            # Version 1.1 Profile has a 123-byte legacy prefix, one mode
            # byte, then Drive. Charge is a little-endian 16-bit value.
            mem[self.p+124:self.p+127] = [39, 0, 39]
            self.primed = True
        if not self.started and mem[self.stage] == 1:
            mem[self.p:self.p+4] = list((0x822607F2).to_bytes(4, 'little'))
            self.started = True

    def done(self, mem):
        if self.started and mem[self.stage] == 1 and mem[self.p+55] == 7:
            self.rest += 1
        else:
            self.rest = 0
        if self.rest < 110:
            return False
        # Validate the recorded case against tools/drive_sim.c --seeds.
        assert mem[self.p+129] == 7 and mem[self.p+130] == 1
        assert int.from_bytes(bytes(mem[self.p+4:self.p+8]), 'little') == 190
        assert int.from_bytes(bytes(mem[self.p:self.p+4]), 'little') == 0x91b6fbb9
        return True


def capture(args):
    rom = args.rom.read_bytes()
    qa = OverdriveReplay(args.rom, rom) if args.qa_overdrive else None
    if args.output is None:
        args.output = Path('build/overdrive-qa.mp4' if qa else 'build/cinder-comet.mp4')
    if args.buttons is None:
        args.buttons = OVERDRIVE if qa else SHOWCASE
    if args.boot is None:
        args.boot = 80 if qa else 78
    if args.frames is None:
        args.frames = 4200 if qa else 3258
    height = 160 if qa else 144
    buttons = {}
    for press in args.buttons:
        when, name = press.split(':')
        buttons.setdefault(int(when), []).append(name)
    args.output.parent.mkdir(exist_ok=True, parents=True)
    gb = PyBoy(BytesIO(rom), window='null', sound_emulated=True)
    samples = []
    try:
        gb.set_emulation_speed(0)
        gb.tick(args.boot, True, True)
        with TemporaryDirectory(dir=args.output.parent) as tmp:
            raw = Path(tmp) / 'picture.mp4'
            with Popen(FFMPEG + [
                '-f','rawvideo','-s',f'160x{height}','-pixel_format','rgba',
                '-framerate',str(RATE),'-i','pipe:0',
                '-vf',f'scale=640:{4*height}:flags=neighbor,setsar=1,format=yuv420p',
                '-codec:v','libx264','-preset','veryfast','-crf','12',str(raw)
            ],stdin=PIPE) as proc:
                for frame in range(args.frames):
                    if qa:
                        qa.before(gb.memory)
                    for name in buttons.get(frame, ()):
                        gb.button(name, delay=3)
                    gb.tick(1, True, True)
                    proc.stdin.write(gb.screen.ndarray.tobytes())
                    if qa:
                        proc.stdin.write(qa.label)
                    samples.append(gb.sound.ndarray[:,0].copy())
                    if frame in args.grab:
                        name = f'{args.output.stem}-{frame:04d}.png'
                        gb.screen.image.save(args.output.with_name(name))
                    if qa and qa.done(gb.memory):
                        break
                else:
                    if qa:
                        raise RuntimeError('QA replay did not reach the secret jackpot')
            if proc.returncode:
                raise RuntimeError('FFmpeg could not encode the picture')
            # PyBoy returns integer samples per frame at an approximate rate.
            # Derive the stream rate from measured sample count to avoid drift.
            signal = np.concatenate(samples)
            assert signal.std() > 0.6, 'No audible PCM signal. Check sound settings.'
            frames = len(samples)
            source_rate = round(len(signal) * RATE / frames)
            fade = max(0., frames/float(RATE) - 0.35)
            run(FFMPEG + [
                '-i',str(raw),'-f','s16le','-ar',str(source_rate),'-ac','1',
                '-i','pipe:0','-af',
                f'highpass=f=22:p=1,volume=1.95,afade=t=out:st={fade:.3f}:d=0.35',
                '-codec:v','copy','-codec:a','aac','-ar','48000','-b:a','160k',
                *(['-metadata',f'title={QA_TITLE}'] if qa else []),
                '-movflags','+faststart',str(args.output)
            ],input=(signal.astype('<i2')*512).tobytes(),check=True)
            print(f'{frames} frames, {len(signal)} samples, {args.output}')
    finally:
        gb.stop(save=False)

if __name__ == '__main__':
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('--rom',type=Path,default=Path('dist/cinder-comet.gbc'))
    parser.add_argument('--output',type=Path)
    parser.add_argument('--boot',type=int)
    parser.add_argument('--frames',type=int)
    parser.add_argument('--buttons',nargs='*')
    parser.add_argument('--qa-overdrive',action='store_true')
    parser.add_argument('--grab',type=int,nargs='*',default=[])
    capture(parser.parse_args())
