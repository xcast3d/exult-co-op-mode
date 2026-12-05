"""Create labeled standing and two-keyframe walk previews from a composite.
Usage: shield_pose_preview.py COMPOSITE.png OUTPUT_DIRECTORY
Uses the composite tool's default 4x scale and 44x46 cells; requires Pillow.
"""
import sys
from pathlib import Path
from PIL import Image, ImageDraw

sheet = Image.open(sys.argv[1]).convert('RGB')
out = Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
def strip(pose):
    image = Image.new('RGB', (704, 208), (64, 96, 56))
    draw = ImageDraw.Draw(image)
    for direction, name in enumerate(('North', 'South', 'West', 'East')):
        image.paste(sheet.crop((pose * 176, direction * 184, (pose + 1) * 176, (direction + 1) * 184)), (direction * 176, 24))
        draw.text((direction * 176 + 60, 5), name, fill='white')
    return image
strip(0).save(out / 'standing-four-directions.png')
frames = [strip(pose) for pose in (1, 2)]
frames[0].save(out / 'walking-diagonal-v4.gif', save_all=True, append_images=frames[1:], duration=220, loop=0, disposal=2, optimize=False)
