"""Label a --combat-preview composite and animate its one-handed poses.
Usage: shield_combat_preview.py COMPOSITE.png OUTPUT_DIRECTORY
Requires Pillow. Animation is a pose review, not combat timing simulation.
"""
import sys
from pathlib import Path
from PIL import Image, ImageDraw

sheet = Image.open(sys.argv[1]).convert('RGB')
out = Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
names = ('North', 'South', 'West', 'East')
poses = ('Ready (3)', 'Raise (4)', 'Reach (5)', 'Strike (6)')
image = Image.new('RGB', (sheet.width + 64, sheet.height + 24), (64, 96, 56))
image.paste(sheet, (64, 24)); draw = ImageDraw.Draw(image)
for i, label in enumerate(poses): draw.text((64 + i * 256 + 64, 5), label, fill='white')
for i, label in enumerate(names): draw.text((3, 24 + i * 256 + 100), label, fill='white')
image.save(out / 'combat-poses-labeled.png')
frames = []
for pose in (0, 1, 2, 3):
    frame = Image.new('RGB', (1024, 280), (64, 96, 56)); draw = ImageDraw.Draw(frame)
    for direction, name in enumerate(names):
        frame.paste(sheet.crop((pose * 256, direction * 256, (pose + 1) * 256, (direction + 1) * 256)), (direction * 256, 24))
        draw.text((direction * 256 + 70, 5), f'{name}: {poses[pose]}', fill='white')
    frames.append(frame)
frames[0].save(out / 'combat-single-sprite.gif', save_all=True, append_images=frames[1:], duration=[600, 300, 300, 450], loop=0, disposal=2, optimize=False)
