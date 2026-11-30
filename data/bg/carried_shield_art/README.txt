Six carried-shield interior sprites, Black Gate palette 0.
One frame per shield, shared by all facing directions and supported poses.
543 buckler, 545 curved heater, 572 wooden, 578 spiked, 609 kite, 663 magic.
Wooden is the user's approved hand edit, preserved at native 16x16.
Other five are first-pass imagegen drafts based on the original game shapes.
Magic retains a bright blue-white border; it adds no new emitted-light effect.
Opaque colors use indices 0-223; transparency is index 255.
Hotspots are canvas centers, with motion/attachment tuned in friendshield.cc.
Edit these native PNGs directly; do not crop or rescale the wooden source.
Repack: python3 tools/friend-mode/carried_shield_art.py OUTPUT_DIRECTORY
(Requires Pillow.) Then make to rebuild qotc_shapes.vga and exult_bg.flx.
Packed artifact: data/bg/carried_shields.shp, custom shape 1102, frames 0-5
in the order above. Original game shield shapes are unchanged.
