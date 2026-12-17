"""Check Overdrive's indexed masters, pose geometry and tile allocations."""
from pathlib import Path
import sys

from PIL import Image

ART = Path(__file__).resolve().parents[1] / 'art'
sys.path.insert(0, str(ART))
import overdrive as artist


def shade(data):
    """2bpp pattern with palette selection removed."""
    return bytes(v & 3 for v in data)


def empty(img, boxes):
    for box in boxes:
        assert not any(shade(img.crop(box).tobytes())), box


def master(draw, width, height, max_tiles):
    path = ART / (draw.__name__ + '.png')
    with Image.open(path) as image:
        assert image.mode == 'P' and image.size == (width, height)
        raw = draw()
        assert image.tobytes() == raw.tobytes(), f'{path.name} pixels are stale'
        assert image.getpalette() == raw.getpalette(), f'{path.name} palette is stale'
        # A shared midnight shade makes tile borders invisible between ramps.
        palette = image.getpalette()
        assert len(palette) == 96
        assert all(palette[i:i+3] == palette[:3] for i in range(0, 96, 12))
        assert all(round(round(v*31/255)*255/31) == v for v in palette)
        patterns = set()
        for y in range(0, height, 8):
            for x in range(0, width, 8):
                pixels = image.crop((x, y, x+8, y+8)).tobytes()
                assert max(pixels) < 32 and min(pixels)//4 == max(pixels)//4, (path.name, x, y)
                patterns.add(shade(pixels))
        assert len(patterns) <= max_tiles, (path.name, len(patterns), max_tiles)
        print(f'{path.stem:<12} {len(patterns):3} patterns, budget {max_tiles}')
    return raw


def unique(img, w, h):
    """A repeat or transparent pose would conceal a state change."""
    seen = set()
    for y in range(0, img.height, h):
        for x in range(0, img.width, w):
            pattern = shade(img.crop((x, y, x+w, y+h)).tobytes())
            assert any(pattern) and pattern not in seen, (w, h, x, y)
            seen.add(pattern)


def main():
    hot = master(artist.overdrive, 160, 144, 64)
    cabinet = artist.cabinet()
    for box in ((56, 16, 96, 32), (0, 112, 160, 128)):
        assert hot.crop(box).tobytes() == cabinet.crop(box).tobytes()
    empty(hot, [(8, 8, 48, 24), (104, 8, 144, 24), (16, 32, 136, 104),
                (8, 120, 64, 128), (72, 120, 88, 128), (96, 120, 152, 128),
                (0, 136, 160, 144)])
    empty(master(artist.ignition, 160, 144, 384), [(0, 120, 160, 136)])
    empty(master(artist.atlas, 160, 144, 192), [(0, 64, 160, 144)])
    # Award text excludes the 8px side rails. Nova reserves 36 tiles for ranks.
    empty(master(artist.rival, 160, 144, 384), [(8, 96, 152, 136)])
    empty(master(artist.nova, 160, 144, 348), [(8, 96, 152, 136)])
    unique(master(artist.relics, 192, 16, 48), 16, 16)
    unique(master(artist.faces, 40, 80, 50), 40, 8)
    unique(master(artist.fire, 64, 8, 8), 8, 8)
    unique(master(artist.ranks, 144, 64, 144), 144, 16)


if __name__ == '__main__':
    main()
