#!/usr/bin/env python3
"""Make a separate, editable 640 study: native-pixel art and character-scale props.

The layout comes from the comparison map; generated assets are deliberately isolated
from the original study and from final art. Run after generate_resolution_comparison.py.
"""
import importlib.util
import json
import sys
import subprocess
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1] / 'assets/exploration'
# The project's existing deterministic raster generator supplies palette and PNG writer.
args = sys.argv[:]
sys.argv = [sys.argv[0]]
spec = importlib.util.spec_from_file_location('comp640', HERE / 'generate_composition_assets.py')
art = importlib.util.module_from_spec(spec)
spec.loader.exec_module(art)
sys.argv = args
n, Canvas = art.n, art.Canvas
n.FORCE = True
out = ROOT / 'comparison/640_refined'
out.mkdir(parents=True, exist_ok=True)

# Every stroke below is in a 640x360 world pixel, with no image interpolation.
# The 8x8 atlas retains the existing tile IDs and nine-slice carpet contract.
a = Canvas(256, 256)
def rect(i, x, y, w, h, color):
    a.r((i % 8) * 32 + x, (i // 8) * 32 + y, w, h, color)
for i in range(64):
    if i in (0, 1):
        rect(i, 0, 0, 32, 32, 2)
        for y in range(0, 32, 8):
            rect(i, 0, y, 32, 1, 0)
            rect(i, 0, y + 1, 32, 1, 3)
            x = (0 if (y // 8 + i) % 2 else 16)
            rect(i, x, y + 1, 1, 7, 0)
            for xx in (4, 12, 22, 28):
                rect(i, (xx + i * 5 + y) % 30, y + 4, 2, 1, 3)
                rect(i, (xx + i * 3 + y + 3) % 30, y + 6, 1, 1, 1)
    elif i in (2, 3, 4, 5, 6):
        rect(i, 0, 0, 32, 32, 1 if i != 3 else 10)
        if i == 3:
            rect(i, 0, 2, 32, 24, 11)
            for x in (0, 16):
                rect(i, x + 1, 3, 14, 19, 12)
                rect(i, x + 2, 4, 12, 17, 10)
                rect(i, x + 4, 6, 8, 13, 11)
                for y in (8, 14):
                    rect(i, x + 7, y, 2, 1, 13)
                    rect(i, x + 6, y + 1, 4, 1, 12)
        else:
            for x in (3, 12, 21, 30): rect(i, x, 3, 2, 22, 3)
        for y, col in ((0, 0), (1, 5), (3, 2), (25, 0), (26, 5), (28, 2), (30, 0)):
            rect(i, 0, y, 32, 1, col)
        if i in (4, 5):
            for x in (2, 27): rect(i, x, 0, 2, 32, 5)
    elif 16 <= i <= 24:
        k = i - 16; row, col = k // 3, k % 3
        rect(i, 0, 0, 32, 32, 10)
        # Repeatable ornamental weave, deliberately subdued behind the character.
        for y in range(2, 32, 8):
            for x in range(2, 32, 8):
                rect(i, x + 2, y, 1, 1, 13)
                rect(i, x + 1, y + 1, 3, 1, 12)
                rect(i, x, y + 2, 1, 1, 13)
                rect(i, x + 2, y + 2, 1, 1, 14)
                rect(i, x + 4, y + 2, 1, 1, 13)
                rect(i, x + 1, y + 3, 3, 1, 12)
                rect(i, x + 2, y + 4, 1, 1, 13)
        if row in (0, 2):
            y = 0 if row == 0 else 25
            for dy, c in ((0, 0), (1, 13), (2, 5), (4, 13), (6, 0)): rect(i, 0, y + dy, 32, 1, c)
        if col in (0, 2):
            x = 0 if col == 0 else 25
            for dx, c in ((0, 0), (1, 13), (2, 5), (4, 13), (6, 0)): rect(i, x + dx, 0, 1, 32, c)
n.png(out / 'tiles.png', a.w, a.h, a.p)
(out / 'tiles.tsj').write_text(json.dumps(dict(type='tileset', version='1.10', name='comparison_640_refined', tilewidth=32, tileheight=32, tilecount=64, columns=8, image='tiles.png', imagewidth=256, imageheight=256, margin=0, spacing=0), indent=2) + '\n')

# A new two-seat sofa is authored at 96x56, approximately three character
# body widths. Its upholstery and feet are drawn at native, not enlarged, pixels.
def sofa():
    c = Canvas(96, 56); r = c.r
    r(5, 9, 86, 40, 0); r(8, 6, 80, 39, 1); r(11, 5, 74, 30, 5)
    r(14, 8, 68, 24, 4); r(17, 10, 62, 20, 3)
    r(46, 9, 2, 23, 1)
    for x in (22, 33, 55, 66):
        for y in (14, 22):
            r(x, y, 1, 1, 6); r(x + 1, y + 1, 1, 1, 2)
    r(7, 29, 82, 21, 0); r(11, 30, 74, 16, 4)
    for x in (13, 49):
        r(x, 31, 34, 12, 5); r(x + 2, 33, 30, 8, 4)
        r(x + 2, 33, 30, 1, 6); r(x + 2, 41, 30, 1, 2)
    for x in (4, 82):
        r(x, 21, 10, 27, 0); r(x + 2, 22, 6, 22, 5)
        r(x + 3, 23, 4, 2, 6); r(x + 2, 44, 6, 2, 2)
    r(12, 48, 72, 3, 28); r(14, 49, 68, 1, 29)
    for x in (13, 78): r(x, 51, 5, 5, 0); r(x + 1, 51, 2, 4, 28)
    return c

def bed(w):
    h = 104; c = Canvas(w, h); r = c.r
    r(2, 5, w-4, 94, 0); r(5, 4, w-10, 93, 28); r(8, 8, w-16, 85, 1)
    r(10, 12, w-20, 78, 4); r(11, 14, w-22, 16, 7)
    pillows = (2 if w > 70 else 1); pw = (w - 28) // pillows
    for i in range(pillows):
        x = 12 + i * pw
        r(x, 14, pw-2, 13, 0); r(x+1, 15, pw-4, 10, 8); r(x+2, 16, pw-6, 1, 9)
    r(10, 32, w-20, 53, 2); r(12, 33, w-24, 49, 3)
    r(12, 34, w-24, 2, 5); r(12, 77, w-24, 1, 5)
    for y in range(41, 73, 8):
        for x in range(18, w-18, 9):
            r(x, y, 1, 1, 6); r(x-1, y+1, 3, 1, 4); r(x, y+2, 1, 1, 6)
    r(4, 2, w-8, 7, 0); r(7, 3, w-14, 3, 28); r(4, 89, w-8, 8, 0); r(7, 90, w-14, 4, 28)
    for x in (8, w-14): r(x, 96, 6, 6, 0); r(x+1, 96, 3, 4, 28)
    return c

def bookshelf():
    c = Canvas(56, 88); r = c.r
    r(1, 2, 54, 84, 0); r(4, 4, 48, 79, 28); r(6, 7, 44, 72, 1)
    for y in (10, 28, 46, 64):
        r(7, y+14, 42, 3, 0); r(7, y+14, 42, 1, 29)
        for x in range(9, 46, 5):
            h = 8 + (x+y) % 6
            r(x, y+14-h, 3, h, (3, 13, 16, 32)[(x//5+y//18)%4]); r(x+1, y+15-h, 1, max(1,h-2), 5)
    r(2, 1, 52, 5, 0); r(5, 2, 46, 2, 29); r(3, 80, 50, 5, 28)
    return c

for name, canvas in (('sofa', sofa()), ('doublebed', bed(96)), ('singlebed', bed(64)), ('bookcase', bookshelf())):
    n.png(out / (name + '.png'), canvas.w, canvas.h, canvas.p)

m = json.loads((ROOT / 'rooms/mansion_compare_640.tmj').read_text())
layers = {layer['name']: layer for layer in m['layers']}
m['tilesets'][0]['source'] = '../comparison/640_refined/tiles.tsj'
# Native size, no texture enlargement. Retain the centre of each base footprint.
replacements = {
 'sofa': ('comparison/640_refined/sofa.png', 96, 56),
 'doublebed': ('comparison/640_refined/doublebed.png', 96, 104),
 'singlebed': ('comparison/640_refined/singlebed.png', 64, 104),
 'bookcase': ('comparison/640_refined/bookcase.png', 56, 88),
 'chair': ('objects/armchair.png', 64, 64),
 'window': ('objects/window.png', 64, 80),
 'mirror': ('objects/mirror.png', 48, 64),
 'console': ('objects/console.png', 80, 64),
 'coat': ('objects/coat_stand.png', 48, 80),
 'pot': ('objects/plant.png', 48, 64),
 'door': ('objects/front_door.png', 64, 64),
 'portrait': ('objects/portrait.png', 32, 48),
 'column': ('objects/mansion_v2_column.png', 24, 64),
 'lamp': ('objects/reference480_floor_lamp.png', 16, 48),
 'oven': ('objects/mansion_v2_oven.png', 32, 48),
 'table': ('objects/mansion_v2_table.png', 48, 32),
 'counter': ('objects/mansion_v2_counter.png', 64, 40),
}
# Read type from shared manifest, independent of atlas_sprite / sprite representation.
spec2 = importlib.util.spec_from_file_location('shared_comparison', HERE / 'generate_resolution_comparison.py')
shared = importlib.util.module_from_spec(spec2)
sys.argv = [sys.argv[0]]
spec2.loader.exec_module(shared)
sys.argv = args
by_name = {o[0]: o[1] for o in shared.objects}
collisions = {o['name']: o for o in layers['collision']['objects']}
for obj in layers['props_depth']['objects']:
    typ = by_name[obj['name']]
    if typ not in replacements:
        continue
    sprite, width, height = replacements[typ]
    cx = obj['x'] + obj['width'] / 2
    bottom = obj['y'] + obj['height']
    # The top row sits against the wall: do not move a wall hanging off-map.
    obj['x'] = round(cx - width / 2)
    obj['y'] = max(0, round(bottom - height))
    obj['width'], obj['height'], obj['type'] = width, height, 'sprite'
    obj['properties'] = [dict(name='sprite', type='string', value=sprite)]
    collision = collisions.get(obj['name'] + ' base')
    if collision:
        collision.update(x=obj['x']+4, y=obj['y']+height-8, width=width-8, height=8)
layers['spawns']['objects'].append(dict(id=604, name='view_sofa', type='', x=1000, y=400,
                                       width=0, height=0, rotation=0, visible=True, properties=[]))
(ROOT / 'rooms/mansion_compare_640_refined.tmj').write_text(json.dumps(m, ensure_ascii=False, indent=2) + '\n')
subprocess.run([sys.executable, str(HERE / 'generate_shadow_monsters.py')], check=True)
print('Wrote refined native 640 atlas, props, and map')
