"""Pack six single-frame interior sprites using Black Gate palette 0.

Usage: carried_shield_art.py OUTPUT_DIRECTORY [--generated-sources DIRECTORY]
Requires Pillow. --generated-sources prepares five new draft native PNGs;
the approved wooden edit is preserved without cropping or resizing.
Without that option, repack the editable native PNGs in data/bg/carried_shield_art.
"""
import argparse
import json
import struct
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2]
ART = ROOT / 'data/bg/carried_shield_art'
SHIELDS = [(543, 'buckler', 12, 12), (545, 'curved-heater', 16, 18),
           (572, 'wooden', 16, 16), (578, 'spiked', 16, 16),
           (609, 'kite', 16, 18), (663, 'magic', 16, 18)]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('output', type=Path)
parser.add_argument('--generated-sources', type=Path)
args = parser.parse_args()
args.output.mkdir(parents=True, exist_ok=True)
ART.mkdir(parents=True, exist_ok=True)
pf = (Path.home() / 'Library/Application Support/Exult/blackgate/static/palettes.flx').read_bytes()
po = struct.unpack_from('<I', pf, 128)[0]
palette = [min(255, c * 4) for c in pf[po:po + 768]]
colors = [tuple(palette[i:i + 3]) for i in range(0, 768, 3)]
cache = {}

def indexed(image):
    pixels = []
    for r, g, b, a in image.convert('RGBA').getdata():
        if a < 128:
            pixels.append(255)
        else:
            rgb = (r, g, b)
            if rgb not in cache:
                cache[rgb] = min(range(224), key=lambda i: sum((c - p) ** 2 for c, p in zip(rgb, colors[i])))
            pixels.append(cache[rgb])
    result = Image.new('P', image.size)
    result.putpalette(palette)
    result.putdata(pixels)
    result.info['transparency'] = 255
    return result

frames, manifest = [], []
preview = Image.new('RGBA', (6 * 160, 192), (64, 96, 56, 255))
for frame, (shape, name, w, h) in enumerate(SHIELDS):
    path = ART / f'{shape}_{name}.png'
    if args.generated_sources:
        if shape == 572:
            image = Image.open(ROOT / 'data/bg/carried_wooden_shield_interior.png').convert('RGBA')
        else:
            image = Image.open(args.generated_sources / f'{shape}-source.png').convert('RGBA')
            bounds = image.getchannel('A').point(lambda a: 255 if a >= 128 else 0).getbbox()
            if bounds is None:
                raise ValueError(f'Empty source for shield {shape}')
            image = image.crop(bounds).resize((w, h), Image.Resampling.NEAREST)
    else:
        image = Image.open(path)
    image = indexed(image)
    image.save(path, transparency=255)
    w, h = image.size
    hx, hy = w // 2, h // 2
    pixels = list(image.getdata())
    data = bytearray(struct.pack('<hhhh', w - hx - 1, hx, hy, h - hy - 1))
    for y in range(h):
        x = 0
        while x < w:
            if pixels[y * w + x] == 255:
                x += 1
                continue
            start = x
            while x < w and pixels[y * w + x] != 255:
                x += 1
            data.extend(struct.pack('<Hhh', (x - start) * 2, start - hx, y - hy))
            data.extend(pixels[y * w + start:y * w + x])
    data.extend(b'\0\0')
    frames.append(bytes(data))
    manifest.append(dict(shape=shape, frame=frame, name=name, size=[w, h], hotspot=[hx, hy], indices=sorted(set(pixels))))
    enlarged = image.convert('RGBA').resize((w * 8, h * 8), Image.Resampling.NEAREST)
    preview.alpha_composite(enlarged, (frame * 160 + (160 - w * 8) // 2, 28))
    ImageDraw.Draw(preview).text((frame * 160 + 10, 6), f'{name} ({shape})', fill='white')
positions, cursor = [], 4 + len(frames) * 4
for frame in frames:
    positions.append(cursor)
    cursor += len(frame)
shape_data = struct.pack('<I', cursor) + struct.pack('<%dI' % len(frames), *positions) + b''.join(frames)
(ROOT / 'data/bg/carried_shields.shp').write_bytes(shape_data)
(args.output / 'frames.json').write_text(json.dumps(manifest, indent=2) + '\n')
preview.save(args.output / 'all-shield-interiors-palette0.png')
print(f'Packed six interior frames, {len(shape_data)} bytes; palette 0, opaque indices 0-223, transparency 255.')
