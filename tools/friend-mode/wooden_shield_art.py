"""Pack a generated 4x2 wooden-shield sheet into palette-0 prototype art.

Requires Pillow. Usage: wooden_shield_art.py SOURCE.png OUTPUT_DIRECTORY [DIAGONAL_INTERIOR.png] [--native-interior]
Rows held/raised; columns north/south/west/east. Emits indexed PNGs,
explicit grip hotspots, and data/bg/carried_wooden_shield.shp.
"""
import json
import struct
import sys
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
native_interior = "--native-interior" in sys.argv
if native_interior:
    sys.argv.remove("--native-interior")
source, output = Path(sys.argv[1]), Path(sys.argv[2])
interior = Image.open(sys.argv[3]).convert("RGBA") if len(sys.argv) > 3 else None
output.mkdir(parents=True, exist_ok=True)
sheet = Image.open(source).convert('RGBA')
palette_file = Path.home() / 'Library/Application Support/Exult/blackgate/static/palettes.flx'
data = palette_file.read_bytes()
offset = struct.unpack_from('<I', data, 128)[0]
palette = [min(255, c * 4) for c in data[offset:offset + 768]]
colors = [tuple(palette[i:i + 3]) for i in range(0, 768, 3)]
frames, manifest = [], []
preview = Image.new('RGBA', (4 * 96, 2 * 144), (64, 96, 56, 255))
for frame in range(8):
    row, col = divmod(frame, 4)
    cell = sheet.crop((round(col * sheet.width / 4), round(row * sheet.height / 2),
                       round((col + 1) * sheet.width / 4), round((row + 1) * sheet.height / 2)))
    if frame == 0 and interior is not None:
        cell = interior.copy()
    # Ignore translucent edge noise before finding the actual sprite bounds.
    alpha = cell.getchannel('A').point(lambda a: 255 if a >= 128 else 0)
    bounds = alpha.getbbox()
    if bounds is None:
        raise ValueError(f'empty sprite cell {frame}')
    if not (frame == 0 and interior is not None and native_interior):
        cell = cell.crop(bounds)
    # Native game dimensions, with narrower independent side views.
    width = (11, 11, 9, 9)[col] if row == 0 else (13, 13, 10, 10)[col]
    height = 17
    if frame == 0 and interior is not None:
        if native_interior:
            width, height = interior.size
        else:
            width = height = 16
    cell = cell.resize((width, height), Image.Resampling.NEAREST)
    pixels = []
    for r, g, b, a in cell.getdata():
        pixels.append(255 if a < 128 else min(range(224), key=lambda i: sum((v - c) ** 2 for v, c in zip((r, g, b), colors[i]))))
    image = Image.new('P', (width, height))
    image.putpalette(palette)
    image.putdata(pixels)
    image.info['transparency'] = 255
    name = f'{"raised" if row else "held"}_{("north", "south", "west", "east")[col]}'
    image.save(output / f'{frame:02d}_{name}.png', transparency=255)
    # Grip between the straps, at the center of this first-pass sprite.
    hx, hy = width // 2, height // 2
    encoded = bytearray(struct.pack('<hhhh', width - hx - 1, hx, hy, height - hy - 1))
    for y in range(height):
        x = 0
        while x < width:
            if pixels[y * width + x] == 255:
                x += 1
                continue
            start = x
            while x < width and pixels[y * width + x] != 255:
                x += 1
            encoded.extend(struct.pack('<Hhh', (x - start) * 2, start - hx, y - hy))
            encoded.extend(pixels[y * width + start:y * width + x])
    encoded.extend(b'\0\0')
    frames.append(bytes(encoded))
    manifest.append(dict(frame=frame, name=name, width=width, height=height, hotspot=[hx, hy], palette_indices=sorted(set(pixels))))
    enlarged = image.convert('RGBA').resize((width * 8, height * 8), Image.Resampling.NEAREST)
    preview.alpha_composite(enlarged, (col * 96 + (96 - enlarged.width) // 2, row * 144 + 4))
header_size = 4 + 4 * len(frames)
positions, cursor = [], header_size
for frame in frames:
    positions.append(cursor)
    cursor += len(frame)
shape = struct.pack('<I', cursor) + struct.pack('<8I', *positions) + b''.join(frames)
(ROOT / 'data/bg/carried_wooden_shield.shp').write_bytes(shape)
(output / 'frames.json').write_text(json.dumps(manifest, indent=2) + '\n')
preview.save(output / 'palette0-preview.png')
print(f'Packed {len(frames)} frames, {len(shape)} bytes; palette 0, opaque indices <224, transparency 255')
