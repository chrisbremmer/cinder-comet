"""Compare displayed CGB tiles against their indexed masters with PyBoy.

After boot the only writes into the emulated game are deterministic RNG state
and, for the star vector, an almost-charged meter. UI actions use buttons.
"""
from io import BytesIO

import numpy as np
from PIL import Image

import rom_math as support


def tile(im, x, y):
    idx = np.asarray(im.crop((x*8, y*8, x*8+8, y*8+8)))
    shades = idx & 3
    pattern = np.packbits(np.stack([shades & 1, shades >> 1], axis=1), axis=2)
    return int(idx[0, 0]) // 4 if shades.any() else 0, pattern.tobytes()


def audit(seed, mode, gross, yawn=False):
    gb = support.PyBoy(BytesIO(support.ROM), window='null', sound_emulated=True)
    gb.set_emulation_speed(0)
    mem = gb.memory
    tiles = 0
    frames = 0
    white = 0
    black = 0
    lengths = []
    started = False
    captured = set()
    sums = {}
    gaze = []
    hot = mode == 'overdrive'
    freight = mode == 'freight'
    rank = sum(gross >= n for n in (25, 50, 100))

    def inject(console):
        mem[support.P:support.P+4] = list(seed.to_bytes(4, 'little'))
        if hot:
            # Charge 39 scales at stake one. The next paid roll adds the last.
            mem[support.P+124:support.P+127] = [39, 0, 39]

    support.hook(gb, 'drive_spin' if hot else 'engine_spin', inject)

    def read(name):
        return mem[support.SYM[name]]

    def tick():
        nonlocal white, black, started, frames
        gb.tick()
        frames += 1
        px = gb.screen.ndarray[:, :, :3]
        if not started:
            started = px.min() < 50 and px.max() > 175
            return
        if px.min() > 170:
            white += 1
        if px.max() < 65:
            black += 1
        elif black:
            lengths.append(black)
            black = 0

    def check(key, path, rect, dest=(0, 0), colors=False):
        nonlocal tiles
        with Image.open('art/'+path+'.png') as im:
            area = im.crop(rect)
        x0, y0 = dest
        for y in range(area.height//8):
            for x in range(area.width//8):
                reg = 0x9800 + (y+y0)*32 + x+x0
                v = mem[0, reg]
                a = mem[1, reg]
                addr = 0x9000 + (v if v < 128 else v-256)*16
                raw = bytes(mem[(a>>3)&1, addr:addr+16])
                palette, pattern = tile(area, x, y)
                assert raw == pattern, (key, x, y, hex(addr), raw, pattern)
                if any(raw):
                    assert a & 7 == palette, (key, x, y, a & 7, palette)
                tiles += 1
        captured.add(key)
        if colors:
            source = np.asarray(area.convert('RGB')).astype(float)
            expected = np.round(source * 31 / 255).astype('uint8') * 8
            actual = gb.screen.ndarray[y0*8:y0*8+area.height, x0*8:x0*8+area.width, :3]
            diff = np.any(expected != actual, axis=2).sum()
            sums[key] = max(int(diff), sums.get(key, 0))
            # Stars overlay the title. Palette 7 animates the crate's metal.
            tolerance = {'title': 180, 'crate': 40}.get(key, 0)
            assert diff <= tolerance, (key, int(diff))

    def expression(number):
        check('pose'+str(number), 'faces', (0, number*8, 40, number*8+8),
              (7, 2 if number < 7 else 3))

    # Test the title before menu input. The lower three tile rows are dynamic.
    for _ in range(180):
        tick()
    check('title', 'ignition', (0, 0, 160, 120), colors=True)
    if hot:
        for _ in range(2):
            gb.button('right', 2)
            for _ in range(8):
                tick()
    gb.button('a', 2)
    prev = None
    wait = 0
    spun = False
    for _ in range(5200):
        tick()
        s = read('stage')
        if prev != s:
            prev = s
            wait = 0
        wait += 1
        if s == 1:
            if wait == 24:
                if spun:
                    break
                check('face', 'cabinet', (48, 0, 104, 16), (6, 0))
                for n in range(15):
                    idx = support.word(mem, 22 + n)
                    check('icon', 'symbols', (idx*24, 0, idx*24+24, 24),
                          (2+n//3*3, 4+n%3*3), colors=True)
            if yawn and wait == 680:
                expression(6)
                expression(8)
            if wait == (720 if yawn else 24):
                gb.button('a', 2)
                spun = True
        if s == 2 and wait >= 6:
            # The first reel tracks left before the remaining four stops.
            if len(gaze) < 5:
                eye = mem[0, 0x9800 + 2*32 + 7]
                if 142 <= eye < 167:
                    number = (eye - 142)//5
                    if number not in gaze:
                        expression(number)
                        gaze.append(number)
            if hot and support.word(mem, 128) and 'crown' not in captured:
                check('crown', 'overdrive', (48, 0, 104, 16), (6, 0))
                check('coils', 'overdrive', (0, 32, 16, 104), (0, 4))
        if s == 6 and wait == 14:
            check('junction', 'junction', (0, 0, 160, 80), colors=True)
            if freight:
                gb.button('right', 2)
        if s == 6 and wait == 23:
            gb.button('a', 2)
        if s == 4 and wait == 34 and 'dragon' not in captured:
            reel = support.word(mem, 61)
            expression(9)
            check('dragon', 'dragon', (0, 0, 24, 72), (2+(reel-1)*3, 4), not hot)
        if s == 8 and wait == 9:
            check('crate', 'cargo', (72, 0, 96, 24), (3, 7), True)
            gb.button('left', 2)
        if s == 8 and wait == 18:
            gb.button('a', 2)
        if s == 9 and wait == 3 and mode == 'sky':
            expression(5)
            expression(7)
        if s == 10 and wait == 30:
            check('award', 'nova' if hot else 'jackpot', (0, 0, 160, 80))
            check('rank', 'ranks', (0, rank*16, 144, rank*16+16), (1, 10))
    else:
        raise AssertionError(('stalled', s))
    assert support.word(mem, 4, 4) == gross, (seed, gross)
    if yawn:
        # This longer run continues through the collection and into Voyage.
        def keys(*buttons):
            for button in buttons:
                gb.button(button, 2)
                for _ in range(30):
                    tick()

        keys('start', 'up', 'up', 'a')
        # The two-digit counter once overwrote the final E.
        at = 0x9800 + 9*32
        heading = ''.join(chr((mem[0, at+x]-160) & 255) for x in range(20))
        assert ' '.join(heading.split()) == 'RELIC CASE 0/12', heading
        check('atlas', 'atlas', (0, 0, 160, 64), colors=True)
        keys('b', 'down', 'a', 'right', 'a')
        for j in range(5):
            if j:
                keys('a' if j == 3 else 'right')
            check('relic'+str(j), 'relics', (j*16, 0, j*16+16, 16),
                  (2, 13 if j < 3 else 12), colors=True)
    assert gaze == [0, 1, 2, 3, 4], gaze
    assert not lengths or max(lengths) <= 16, lengths
    required = {'title', 'face', 'icon', 'award', 'rank', 'crate' if freight else 'dragon'}
    required.update({'crown', 'coils'} if hot else {'junction'})
    if mode == 'sky':
        required.update({'pose5', 'pose7'})
    if yawn:
        required.update({'pose6', 'pose8'})
    assert required <= captured, captured
    print(f'{seed:08x} {mode} rank {rank+1}, {tiles} 2bpp patterns, frames {frames}, '
          f'white {white}, dark {lengths}, color diffs {sums}', flush=True)
    gb.stop(False)
    return white


if __name__ == '__main__':
    total = audit(0xc5096fc6, 'sky', 14)
    total += audit(0xdba10702, 'sky', 33)
    total += audit(0xa8635799, 'freight', 57)
    total += audit(0x2ad5305c, 'freight', 104, yawn=True)
    total += audit(0x822607f2, 'overdrive', 190)
    assert total == 0, f'{total} white frames'
