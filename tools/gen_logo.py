#!/usr/bin/env python3
"""Generates the TrackCard logo files (SVG and PNG).
Usage: gen_logo.py assets/Montserrat-wght.ttf docs/logo"""
import math, os, sys
import cairosvg
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
NAVY, BLUE, WHITE, GREY = '#0D1424', '#5CC8FF', '#F2F5FB', '#9AA6BD'
ttf, out = sys.argv[1], sys.argv[2]; os.makedirs(out, exist_ok=True)
fonts = {}
def text(s, x, y, size, fill, weight=700, anchor='l', track=0):
    """Text as outlines, so no font is needed to view the files. Returns (svg, width)"""
    if weight not in fonts: fonts[weight] = instantiateVariableFont(TTFont(ttf), {'wght': weight})
    f = fonts[weight]; gs, cmap, k = f.getGlyphSet(), f.getBestCmap(), size / f['head'].unitsPerEm
    w = sum(gs[cmap[ord(c)]].width * k + track for c in s) - track
    x -= {'l': 0, 'm': w / 2, 'r': w}[anchor]; d = []
    for c in s:
        p = SVGPathPen(gs, lambda v: f'{v:.1f}'.rstrip('0').rstrip('.')); gs[cmap[ord(c)]].draw(TransformPen(p, (k, 0, 0, -k, x, y))); d.append(p.getCommands()); x += gs[cmap[ord(c)]].width * k + track
    return f'<path fill="{fill}" d="{"".join(d)}"/>', w
def arc(cx, cy, r, a, b):
    P = lambda t: f'{cx + r * math.cos(math.radians(t)):.1f} {cy + r * math.sin(math.radians(t)):.1f}'
    return f'M{P(a)}A{r} {r} 0 0 1 {P(b)}'
DEFS = f'''<defs><linearGradient id="d" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#5CC8FF"/><stop offset=".5" stop-color="#7C8CFF"/><stop offset="1" stop-color="#D65CE0"/></linearGradient>
<linearGradient id="b" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#22304F"/><stop offset="1" stop-color="{NAVY}"/></linearGradient></defs>'''
def icon(tile=True):
    cx, cy = 256, 206
    s = ['' if not tile else '<rect width="512" height="512" rx="112" fill="url(#b)"/>',
         f'<path fill="url(#d)" fill-rule="evenodd" d="M{cx-156} {cy}a156 156 0 1 0 312 0a156 156 0 1 0-312 0zM{cx-27} {cy}a27 27 0 1 1 54 0a27 27 0 1 1-54 0z"/>',
         f'<g fill="none" stroke="#fff" stroke-linecap="round" stroke-width="9" stroke-opacity=".75"><path d="{arc(cx, cy, 128, -72, -28)}"/><path d="{arc(cx, cy, 98, -72, -28)}"/></g>',
         f'<circle cx="{cx}" cy="{cy}" r="48" fill="none" stroke="#fff" stroke-opacity=".55" stroke-width="7"/>',
         # memory card with a gap around it so that it stands out from the disc
         f'<path fill="{WHITE}" stroke="{NAVY}" stroke-width="14" paint-order="stroke" d="M154 250h204a26 26 0 0 1 26 26v158a26 26 0 0 1-26 26H154a26 26 0 0 1-26-26V276a26 26 0 0 1 26-26z"/>',
         f'<rect x="152" y="274" width="208" height="118" rx="14" fill="{NAVY}"/>',
         f'<path fill="{BLUE}" stroke="{BLUE}" stroke-width="8" stroke-linejoin="round" d="M180 306v42l34-21z"/>',
         text('03', 292, 354, 76, BLUE, 700, 'm')[0],
         f'<rect x="176" y="370" width="160" height="7" rx="3.500" fill="#2B3B5E"/><rect x="176" y="370" width="96" height="7" rx="3.500" fill="{BLUE}"/>']
    s += [f'<rect x="{172 + i * 36}" y="412" width="24" height="30" rx="5" fill="{GREY}"/>' for i in range(5)]
    return ''.join(s)
svg = lambda w, h, body: f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}">{DEFS}{body}</svg>\n'
def write(name, w, h, body, *sizes):
    s = svg(w, h, body); open(f'{out}/{name}.svg', 'w').write(s)
    for px in sizes: cairosvg.svg2png(bytestring=s.encode(), write_to=f'{out}/{name}{"" if len(sizes) == 1 else "-" + str(px)}.png', output_width=px)
write('icon', 512, 512, icon(), 512, 128, 32)
write('mark', 512, 512, icon(False), 512) # without the tile, also used by gen_assets.py
for name, c, b in ('logo-light', '#141C30', '#0B7FC2'), ('logo-dark', WHITE, BLUE):
    a, w = text('Track', 300, 170, 124, c, 700, track=-2); e, w2 = text('Card', 300 + w - 2, 170, 124, b, 700, track=-2)
    write(name, math.ceil(300 + w + w2 + 14), 256, f'<g transform="scale(.5)">{icon()}</g>{a}{e}', 1200)
a, w = text('Track', 0, 0, 132, WHITE, 700, track=-2); e, w2 = text('Card', w - 2, 0, 132, BLUE, 700, track=-2)
x = 480
l1, _ = text('Audio CD player for the PS2,', x + 6, 396, 33, GREY, 500); l2, _ = text('with track and time on your memory card', x + 6, 440, 33, GREY, 500)
write('social-preview', 1280, 640, f'<rect width="1280" height="640" fill="url(#b)"/><g transform="translate(-14 60)">{icon(False)}</g><g transform="translate({x} 318)">{a}{e}</g>{l1}{l2}', 1280)
