#!/usr/bin/env python3
"""Erzeugt src/assets.c/.h: Schriftatlas (8 Bit Alpha) und die CD-Grafiken.
Aufruf: gen_assets.py assets/Montserrat-wght.ttf src"""
import math, sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter
ttf, out = sys.argv[1], sys.argv[2]
ASCII = ''.join(map(chr, range(32, 127)))
EXTRA = 'äöüÄÖÜß·–'
FONTS = [('F_KLEIN', 17, 600, ASCII + EXTRA), ('F_TEXT', 23, 600, ASCII + EXTRA), ('F_GROSS', 62, 600, '0123456789:-')]
W, H = 512, 256
atlas = Image.new('L', (W, H), 0)
x = y = 1; zeile = 0; tab = []; meta = []
for name, px, gew, chars in FONTS:
    f = ImageFont.truetype(ttf, px); f.set_variation_by_axes([gew])
    asc, desc = f.getmetrics(); start = len(tab)
    for c in sorted(set(chars)):
        l, t, r, b = f.getbbox(c, anchor='ls'); w, h = max(r - l, 0), max(b - t, 0)
        if x + w + 2 > W: x, y, zeile = 1, y + zeile + 2, 0
        assert y + h + 1 < H, 'Atlas voll'
        if w and h: ImageDraw.Draw(atlas).text((x - l, y - t), c, font=f, fill=255, anchor='ls')
        tab.append((ord(c), x, y, w, h, l, t, round(f.getlength(c) * 16)))
        x += w + 2; zeile = max(zeile, h)
    kap = -f.getbbox('H', anchor='ls')[1] if 'H' in chars else -f.getbbox('0', anchor='ls')[1]
    meta.append((name, start, len(tab) - start, asc, desc, kap)); x, y, zeile = 1, y + zeile + 2, 0
print('Atlas belegt bis Zeile', y)
def disc(n=256, s=4):
    N = n * s; im = Image.new('RGBA', (N, N)); p = im.load(); m = N / 2
    import colorsys
    for j in range(N):
        for i in range(N):
            dx, dy = i + .5 - m, j + .5 - m; r = math.hypot(dx, dy) / m
            if r > .985 or r < .125: continue
            a = math.atan2(dy, dx); a2 = (a % math.pi) / math.pi
            base = .30 + .05 * math.cos(2 * (a - .7))
            if r > .40:
                gl = max(0, math.cos(2 * (a + .95))) ** 5
                hue = (a2 * 2.0 + r * .55) % 1
                sat = .55 * gl + .10
                val = base + .50 * gl + .03 * math.sin(r * 420)
                if r > .965: sat, val = .05, base + .18
                R, G, B = colorsys.hsv_to_rgb(hue, min(sat, 1), min(max(val, 0), 1)); A = 255
            elif r > .36: R = G = B = base + .16; A = 255
            else: R, G, B = .62, .68, .78; A = 70 if r > .16 else 150
            p[i, j] = (int(R * 255), int(G * 255), int(B * 255), A)
    return im.resize((n, n), Image.LANCZOS)
def label(n=128, s=4):
    """dreht sich: Aufdruck im Innenbereich"""
    N = n * s; im = Image.new('RGBA', (N, N)); d = ImageDraw.Draw(im); m = N / 2
    def ring(r, w, c, a0=0, a1=360): d.arc([m - r * m, m - r * m, m + r * m, m + r * m], a0, a1, fill=c, width=int(w * m))
    d.ellipse([m * .02, m * .02, N - m * .02, N - m * .02], fill=(22, 30, 48, 255))
    ring(.93, .03, (92, 200, 255, 255), 200, 340); ring(.93, .03, (92, 200, 255, 90), 20, 160)
    f = ImageFont.truetype(ttf, int(N * .13)); f.set_variation_by_axes([700])
    d.text((m, m * .33), 'CD', font=f, fill=(235, 240, 250, 255), anchor='mm')
    d.text((m, N - m * .33), '44.1', font=f, fill=(92, 200, 255, 255), anchor='mm')
    d.ellipse([m - m * .36, m - m * .36, m + m * .36, m + m * .36], fill=(0, 0, 0, 0))
    return im.resize((n, n), Image.LANCZOS)
D, L = disc(), label()
def cdat(name, data, typ, per):
    return f'{typ} {name}[] __attribute__((aligned(128))) = {{\n' + '\n'.join(','.join(map(str, data[i:i + per])) + ',' for i in range(0, len(data), per)) + '\n};\n'
rgba = lambda im: [r | g << 8 | b << 16 | ((a + 1) // 2) << 24 for r, g, b, a in im.getdata()]
with open(out + '/assets.h', 'w') as h:
    h.write('/* erzeugt von tools/gen_assets.py */\n#ifndef ASSETS_H\n#define ASSETS_H\n#define ATLAS_W %d\n#define ATLAS_H %d\n#define DISC_N %d\n#define LABEL_N %d\n' % (W, H, D.width, L.width))
    h.write('enum { %s };\n' % ', '.join(m[0] for m in meta))
    h.write('typedef struct { unsigned short code, u, v; unsigned char w, h; signed char ox, oy; unsigned short adv16; } glyph_t;\ntypedef struct { short start, zahl, oben, unten, kap; } font_t;\n')
    h.write('extern const glyph_t glyphen[];\nextern const font_t schriften[];\nextern unsigned char atlas[];\nextern unsigned int disc_bild[], label_bild[];\n#endif\n')
with open(out + '/assets.c', 'w') as c:
    c.write('/* erzeugt von tools/gen_assets.py - Schrift: Montserrat (SIL OFL 1.1) */\n#include "assets.h"\nconst glyph_t glyphen[] = {\n' + '\n'.join('{%d,%d,%d,%d,%d,%d,%d,%d},' % t for t in tab) + '\n};\n')
    c.write('const font_t schriften[] = {%s};\n' % ', '.join('{%d,%d,%d,%d,%d}' % m[1:] for m in meta))
    c.write(cdat('atlas', list(atlas.getdata()), 'unsigned char', 64) + cdat('disc_bild', rgba(D), 'unsigned int', 16) + cdat('label_bild', rgba(L), 'unsigned int', 16))
