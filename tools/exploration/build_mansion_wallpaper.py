#!/usr/bin/env python3
"""Draw editable 320px mansion wallpaper and apply it to the two camera maps.

Artwork is drawn at 16px, then doubled for the 640-world map. Re-running is
safe: only this script's own atlas, tilesets and wall cells are changed.
"""
import json
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2] / 'assets/exploration'
OUT = ROOT / 'wallpaper'
OUT.mkdir(exist_ok=True)

def wall(kind):
    im = Image.new('RGBA', (16, 16), '#252d43')
    d = ImageDraw.Draw(im)
    # A quiet, repeating woven stripe and small damask, legible at native size.
    d.rectangle((0, 0, 2, 15), fill='#29334a')
    d.line((3, 0, 3, 15), fill='#344057')
    d.line((12, 0, 12, 15), fill='#20283b')
    d.line((14, 0, 14, 15), fill='#2d374e')
    for cy in (3, 11):
        d.point((8, cy-2), fill='#43516a')
        d.line((7, cy-1, 9, cy-1), fill='#3c4960')
        d.line((6, cy, 10, cy), fill='#43516a')
        d.line((7, cy+1, 9, cy+1), fill='#3c4960')
        d.point((8, cy+2), fill='#43516a')
    if kind == 'top':
        d.rectangle((0, 0, 15, 2), fill='#111a2b')
        d.line((0, 2, 15, 2), fill='#647087')
        d.line((0, 3, 15, 3), fill='#313b51')
    if kind == 'bottom':
        d.rectangle((0, 11, 15, 15), fill='#1b2639')
        d.line((0, 11, 15, 11), fill='#657083')
        d.line((0, 12, 15, 12), fill='#344157')
        d.line((0, 15, 15, 15), fill='#10192b')
    if kind in ('tear_a', 'tear_b'):
        # Jagged paper edge, with cool worn wood planks behind it.
        poly = ([(3, 4), (7, 3), (8, 5), (11, 5), (10, 8), (13, 9), (11, 13), (6, 12), (4, 14), (3, 10), (1, 9)]
                if kind == 'tear_a' else
                [(5, 1), (10, 1), (9, 3), (12, 5), (11, 8), (13, 10), (10, 12), (7, 11), (4, 13), (4, 9), (2, 7), (5, 5)])
        d.polygon(poly, fill='#64566a', outline='#8690a0')
        d.line((3, 7, 11, 7), fill='#383543')
        d.line((4, 10, 11, 10), fill='#383543')
        d.line((5, 6, 9, 6), fill='#827481')
        d.line((6, 9, 10, 9), fill='#827481')
        d.point((4, 4), fill='#abb0b5')
    return im

kinds = ['top', 'body', 'tear_a', 'tear_b', 'bottom']
atlas = Image.new('RGBA', (16 * len(kinds), 16))
for i, kind in enumerate(kinds):
    atlas.paste(wall(kind), (16*i, 0))
for size in (16, 32):
    sheet = atlas if size == 16 else atlas.resize((160, 32), Image.Resampling.NEAREST)
    sheet.save(OUT / f'mansion_wallpaper_{size}.png')
    ts = {'type':'tileset', 'version':'1.10', 'name':f'mansion_wallpaper_{size}',
          'tilewidth':size, 'tileheight':size, 'tilecount':len(kinds), 'columns':len(kinds),
          'image':f'mansion_wallpaper_{size}.png', 'imagewidth':sheet.width,
          'imageheight':sheet.height, 'margin':0, 'spacing':0}
    (OUT / f'mansion_wallpaper_{size}.tsj').write_text(json.dumps(ts, indent=2)+'\n')

for filename, size, first in [('mansion_compare_640_pixel320_mana.tmj', 32, 6600),
                              ('mansion_essentials_bedroom.tmj', 16, 2500)]:
    path = ROOT / 'rooms' / filename
    m = json.loads(path.read_text())
    source = f'../wallpaper/mansion_wallpaper_{size}.tsj'
    m['tilesets'] = [t for t in m['tilesets'] if t['source'] != source]
    m['tilesets'].append({'firstgid':first, 'source':source})
    layer = next(l for l in m['layers'] if l['name'] == 'walls')
    width = m['width']
    for y in range(3):
        for x in range(width):
            kind = 0 if y == 0 else 4 if y == 2 else 1
            # Individual damaged strips are deliberately sparse, not a repeating texture.
            if y == 1 and x in ((5, 16, 31, 43, 58, 69, 82, 91) if size == 32 else (4, 15)):
                kind = 2 if x % 2 else 3
            layer['data'][y * width + x] = first + kind
    path.write_text(json.dumps(m, ensure_ascii=False, indent=2)+'\n')
print('Built wallpaper and updated both 320px camera maps')
