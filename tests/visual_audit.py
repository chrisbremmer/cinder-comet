"""Exercise the built ROM and compare VRAM to the indexed masters, in memory."""
from io import BytesIO

import numpy as np
from PIL import Image

import rom_math as support


def tile(im, x, y):
    idx = np.asarray(im.crop((x*8, y*8, x*8+8, y*8+8)))
    shades = idx & 3
    pattern = np.packbits(np.stack([shades & 1, shades >> 1], axis=1), axis=2)
    return int(idx[0, 0]) // 4 if shades.any() else 0, pattern.tobytes()


def audit(seed, freight):
    gb = support.PyBoy(BytesIO(support.ROM), window='null', sound_emulated=True)
    gb.set_emulation_speed(0)
    mem = gb.memory
    tiles = 0
    white = 0
    black = 0
    lengths = []
    started = False
    captured = set()
    sums = {}

    def inject(console):
        mem[support.P:support.P+4] = list(seed.to_bytes(4, 'little'))

    support.hook(gb, 'engine_spin', inject)

    def read(name):
        return mem[support.SYM[name]]

    def tick():
        nonlocal white, black, started
        gb.tick()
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
        im = Image.open('art/'+path+'.png')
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

    # Let the title settle before checking its upper 15 rows.
    for _ in range(180):
        tick()
    check('title', 'title', (0, 0, 160, 120), colors=True)
    gb.button('a', 2)
    prev = None
    wait = 0
    spun = False
    for i in range(4200):
        tick()
        s = read('stage')
        if prev != s:
            prev = s
            wait = 0
        wait += 1
        if s == 1 and wait == 24:
            if spun:
                break
            check('face', 'cabinet', (48, 0, 104, 16), (6, 0))
            for n in range(15):
                idx = support.word(mem, 22 + n)
                check('icon', 'symbols', (idx*24, 0, idx*24+24, 24),
                      (2+n//3*3, 4+n%3*3), colors=True)
            gb.button('a', 2)
            spun = True
        if s == 6 and wait == 14:
            check('junction', 'junction', (0, 0, 160, 80), colors=True)
            if freight:
                gb.button('right', 2)
        if s == 6 and wait == 23:
            gb.button('a', 2)
        if s == 4 and wait == 34 and 'dragon' not in captured:
            reel = support.word(mem, 61)
            check('dragon', 'dragon', (0, 0, 24, 72), (2+(reel-1)*3, 4), True)
        if s == 8 and wait == 9:
            check('crate', 'cargo', (72, 0, 96, 24), (3, 7), True)
            gb.button('left', 2)
        if s == 8 and wait == 18:
            gb.button('a', 2)
        if s == 10 and wait == 30:
            check('award', 'jackpot', (0, 0, 160, 96))
    else:
        raise AssertionError(('stalled', s))
    assert not lengths or max(lengths) <= 16, lengths
    required = {'title', 'face', 'icon', 'junction', 'award', 'crate' if freight else 'dragon'}
    assert required <= captured, captured
    print(f'{seed:08x} {tiles} 2bpp patterns, frames {i}, white {white}, '
          f'dark {lengths}, color diffs {sums}', flush=True)
    gb.stop(False)
    return white


if __name__ == '__main__':
    total = audit(0x2ad5305c, True) + audit(0xdba10702, False)
    assert total == 0, f'{total} white frames'
