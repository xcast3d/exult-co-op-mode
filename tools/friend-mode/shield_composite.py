"""Draw party figures with their carried shield, as the game would, to PNGs
(docs/friend-mode/shield-in-world.md; 2026-11-30).

Reads the art and placement tables from friendshield.cc, so what it draws is
what the game draws.  Art shapes past the game's own come from our
data/bg/qotc_shapes.vga (run `make` first after adding art there).

Optional --combat-preview uses larger cells and poses 3-6.
--single-shield-frame N overrides shield art for visual experiments only.

Usage: python3 -I shield_composite.py [--shield 572] [--weapon 547] [--scale 4] [--out DIR] [figure...]
  -> shield_<shield>_<figure>.png in DIR (default here): rows north, south, west, east
     (west/east use independent art when supplied, otherwise reflected); columns
     the poses 0-9 (standing, two steps, ready, the strikes).
Default figures: the Avatar (721, 989) and the companions."""
import math, os, re, struct, sys, zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))
STATIC = os.path.expanduser('~/Library/Application Support/Exult/blackgate/static/')

# Party figures: the Avatar (male, female), Iolo, Shamino, Dupre, Spark, Jaana.
FIGURES = [721, 989, 465, 487, 488, 489, 490]
POSES = list(range(10))
AVATAR_HEIGHT = 24


def read_tables():
    src = open(os.path.join(ROOT, 'friendshield.cc')).read()

    def block(tag):
        m = re.search(r'// ' + tag + r'\n[^{]*\{(.*?)\n\t\};', src, re.S)
        return [[int(n) if n.lstrip('-').isdigit() else n == 'true' for n in re.findall(r'-?\d+|true|false', row)]
                for row in re.findall(r'\{([^{}]*)\}', m.group(1))]
    art = {r[0]: r for r in block('shield-art-table')}
    north = block('shield-place-north')
    south = block('shield-place-south')
    nudge = {r[0]: r for r in block('shield-figure-nudge')}
    return art, north, south, nudge, block('shield-place-south-combat'), block('shield-place-west-combat'), block('shield-place-east-combat')


class Vga:
    def __init__(self, path):
        self.data = open(path, 'rb').read() if os.path.exists(path) else b''

    def frames(self, shape):
        v = self.data
        if 0x80 + 8 * shape + 8 > len(v):
            return None
        off, ln = struct.unpack_from('<II', v, 0x80 + 8 * shape)
        if not ln:
            return None
        first = struct.unpack_from('<I', v, off + 4)[0]
        out = []
        for f in range((first - 4) // 4):
            fo = off + struct.unpack_from('<I', v, off + 4 + 4 * f)[0]
            rx, lx, ay, by = struct.unpack_from('<hhhh', v, fo)
            img = [[None] * (lx + rx + 1) for _ in range(ay + by + 1)]
            p = fo + 8
            while True:
                n = struct.unpack_from('<H', v, p)[0]
                p += 2
                if n == 0:
                    break
                x, y = struct.unpack_from('<hh', v, p)
                p += 4
                x += lx
                y += ay
                cnt = n >> 1
                if n & 1:
                    while cnt > 0:
                        b = v[p]
                        p += 1
                        k = b >> 1
                        if b & 1:
                            for i in range(k):
                                img[y][x + i] = v[p]
                            p += 1
                        else:
                            for i in range(k):
                                img[y][x + i] = v[p + i]
                            p += k
                        x += k
                        cnt -= k
                else:
                    for i in range(cnt):
                        img[y][x + i] = v[p + i]
                    p += cnt
            out.append(Frame(img, lx, ay))
        return out


class Frame:
    def __init__(self, img, hx, hy):    # hx, hy: the hot spot's pixel.
        self.img, self.hx, self.hy = img, hx, hy

    def empty(self):
        return not any(c is not None for row in self.img for c in row)

    def mirrored(self):    # Bit 32: the game swaps x and y.
        return Frame([list(col) for col in zip(*self.img)], self.hy, self.hx)

    def resized(self, along, across):    # As Resize() in friendshield.cc.
        h, w = len(self.img), len(self.img[0])
        a, b = along / 100.0, across / 100.0
        p, q = (a + b) / 2, (a - b) / 2
        ip, iq = (1 / a + 1 / b) / 2, (1 / a - 1 / b) / 2
        cx, cy = (w - 1) / 2.0, (h - 1) / 2.0
        nw = math.floor(2 * (p * cx + abs(q) * cy) + 0.5) + 1
        nh = math.floor(2 * (abs(q) * cx + p * cy) + 0.5) + 1
        img = [[None] * nw for _ in range(nh)]
        for y in range(nh):
            for x in range(nw):
                dx, dy = x - (nw - 1) / 2.0, y - (nh - 1) / 2.0
                sx = math.floor(ip * dx + iq * dy + cx + 0.5)
                sy = math.floor(iq * dx + ip * dy + cy + 0.5)
                if 0 <= sx < w and 0 <= sy < h:
                    img[y][x] = self.img[sy][sx]
        return Frame(img, nw // 2, nh // 2)


def scaled(d, height):    # As in Carried_shield_find: rounded away from zero.
    n = abs(d) * height + AVATAR_HEIGHT // 2
    return -(n // AVATAR_HEIGHT) if d < 0 else n // AVATAR_HEIGHT


def main():
    args = sys.argv[1:]
    shield, scale = 572, 4
    if '--shield' in args:
        i = args.index('--shield')
        shield = int(args[i + 1])
        del args[i:i + 2]
    if '--scale' in args:
        i = args.index('--scale')
        scale = int(args[i + 1])
        del args[i:i + 2]
    combat_preview = '--combat-preview' in args
    if combat_preview:
        args.remove('--combat-preview')
    single_frame = None
    if '--single-shield-frame' in args:
        i = args.index('--single-shield-frame')
        single_frame = int(args[i + 1])
        del args[i:i + 2]
    poses = list(range(3, 7)) if combat_preview else POSES
    weapon = None
    if '--weapon' in args:
        i = args.index('--weapon')
        weapon = int(args[i + 1])
        del args[i:i + 2]
    out = '.'
    if '--out' in args:
        i = args.index('--out')
        out = args[i + 1]
        del args[i:i + 2]
    figures = [int(a) for a in args] or FIGURES

    shapes = Vga(STATIC + 'shapes.vga')
    ours = Vga(os.path.join(ROOT, 'data', 'bg', 'qotc_shapes.vga'))
    pf = open(STATIC + 'palettes.flx', 'rb').read()
    po = struct.unpack_from('<I', pf, 0x80)[0]
    pal = [min(255, c * 4) for c in pf[po:po + 768]]
    art_table, north, south, nudge, south_combat, west_combat, east_combat = read_tables()
    wihh = open(STATIC + 'wihh.dat', 'rb').read() if weapon is not None else b''

    def hand_offset(shape, frame):
        offset = struct.unpack_from('<H', wihh, shape * 2)[0]
        if offset < 2048 or offset + 64 > len(wihh):
            return None
        x, y = wihh[offset + frame * 2:offset + frame * 2 + 2]
        return (x, y) if x <= 63 and y <= 63 else None

    weapon_art = shapes.frames(weapon) if weapon is not None else None
    if shield not in art_table:
        sys.exit('no art for shield %d in friendshield.cc' % shield)
    _, art_shape, held_n, held_s, raised_n, raised_s, along, across, *sides = art_table[shield]
    art = ours.frames(art_shape) if art_shape >= 1024 else shapes.frames(art_shape)
    if not art:
        sys.exit('no frames for art shape %d' % art_shape)

    def art_frame(n, mirrored):
        f = art[n] if along == 100 and across == 100 else art[n].resized(along, across)
        return f.mirrored() if mirrored else f

    cw, ch = (64, 64) if combat_preview else (44, 46)
    for fig in figures:
        F = shapes.frames(fig)
        height = F[0].hy
        dxn, dyn = (nudge[fig][1], nudge[fig][2]) if fig in nudge else (0, 0)
        W, H = cw * len(poses), ch * 4
        px = [[(64, 96, 56)] * W for _ in range(H)]

        def blit(f, x, y):
            for j, row in enumerate(f.img):
                for i, c in enumerate(row):
                    X, Y = x - f.hx + i, y - f.hy + j
                    if c is not None and cell_left <= X < cell_left + cw and cell_top <= Y < cell_top + ch:
                        px[Y][X] = tuple(pal[3 * c:3 * c + 3])

        for row, (south_facing, mirrored) in enumerate([(False, False), (True, False), (False, True), (True, True)]):
            for k, pose in enumerate(poses):
                cell_left, cell_top = k * cw, row * ch
                figure = F[pose + (16 if south_facing else 0)]
                if figure.empty():
                    continue    # The game shows the other strike's frame.
                place = (south if south_facing else north)[pose]
                if 3 <= pose <= 6:
                    if mirrored:
                        place = (east_combat if south_facing else west_combat)[pose - 3]
                    elif south_facing:
                        place = south_combat[pose - 3]
                dx = scaled(place[0], height) + dxn
                dy = scaled(place[1], height) + dyn
                if not mirrored and pose <= 2:
                    tuck = 2 if not south_facing and pose == 1 else 4 if not south_facing and pose == 2 else 3
                    dx += scaled(tuck, height)
                n = (raised_s if south_facing else raised_n) if place[2] else (held_s if south_facing else held_n)
                independent = mirrored and bool(sides)
                if independent:
                    n = sides[(2 if place[2] else 0) + (1 if south_facing else 0)]
                shared_standing = shield == 572 and pose == 0
                if shared_standing:
                    n = held_n
                if single_frame is not None:
                    n = single_frame
                pic = art_frame(n, mirrored and not independent and not shared_standing and single_frame is None)
                if mirrored:
                    figure = figure.mirrored()
                    dx, dy = dy, dx
                    if independent:
                        dy += scaled(sides[5] if south_facing else sides[4], height)
                if mirrored and 3 <= pose <= 6:
                    dy -= 2
                    if not south_facing:
                        dx += 1
                if not south_facing and not mirrored and pose == 0:
                    dx -= 1
                    dy += 1
                if not south_facing and mirrored and pose == 0:
                    dx += 2
                    dy -= 1
                X, Y = k * cw + (48 if combat_preview else 36), row * ch + (48 if combat_preview else 40)
                blit(pic, X + dx, Y + dy)
                blit(figure, X, Y)
                if weapon_art:
                    # Match Actor::figure_weapon_pos and paint_weapon ordering.
                    actor_frame = pose + (16 if south_facing else 0)
                    weapon_frame = (4 if actor_frame in (4, 7, 22, 25) else
                                    3 if actor_frame in (5, 8, 21, 24) else
                                    2 if actor_frame in (6, 9, 20, 23) else 1)
                    hand = hand_offset(fig, actor_frame)
                    grip = hand_offset(weapon, weapon_frame)
                    if hand and grip and weapon_frame < len(weapon_art):
                        wx, wy = grip[0] - hand[0], grip[1] - hand[1]
                        wf = weapon_art[weapon_frame]
                        if mirrored:
                            wx, wy = wy, wx
                            wf = wf.mirrored()
                        blit(wf, X + wx, Y + wy)
        raw = b''.join((b'\0' + b''.join(bytes(c) * scale for c in r)) * scale for r in px)

        def chunk(t, d):
            return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
        name = 'shield_%d_%d%s.png' % (shield, fig, ('_weapon_%d' % weapon if weapon is not None else '') + ('_combat' if combat_preview else ''))
        name = os.path.join(out, name)
        open(name, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', W * scale, H * scale, 8, 2, 0, 0, 0))
                               + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))
        print(name)


if __name__ == '__main__':
    main()
