#!/usr/bin/env python3
"""Create native 320px architectural modules and apply them to the mansion.

Run after build_mansion_wallpaper.py. Changes only this script's tiles and
named map objects, so the previous wallpaper and other maps remain available.
"""
import json
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2] / 'assets/exploration'
OUT = ROOT / 'architecture_320'
OUT.mkdir(exist_ok=True)
INK, EDGE, LIGHT, FACE, CORE = '#0c111d', '#252b39', '#626477', '#343345', '#171b28'

def module(mask):
    # Cardinal mask: N=1 E=2 S=4 W=8. Draw connected wall cap with visible edges.
    im = Image.new('RGBA', (16, 16))
    d = ImageDraw.Draw(im)
    d.rectangle((3, 3, 12, 12), fill=INK)
    if mask & 1: d.rectangle((3, 0, 12, 8), fill=INK)
    if mask & 2: d.rectangle((7, 3, 15, 12), fill=INK)
    if mask & 4: d.rectangle((3, 7, 12, 15), fill=INK)
    if mask & 8: d.rectangle((0, 3, 8, 12), fill=INK)
    d.rectangle((4, 4, 11, 11), fill=FACE)
    if mask & 1: d.rectangle((4, 0, 11, 7), fill=FACE)
    if mask & 2: d.rectangle((8, 4, 15, 11), fill=FACE)
    if mask & 4: d.rectangle((4, 8, 11, 15), fill=FACE)
    if mask & 8: d.rectangle((0, 4, 7, 11), fill=FACE)
    # The upper glint and lower shadow distinguish wall thickness from a line.
    if mask == 10:
        d.line((0, 4, 15, 4), fill=LIGHT); d.rectangle((0, 6, 15, 9), fill=CORE)
        d.line((0, 10, 15, 10), fill=EDGE)
    elif mask == 5:
        d.line((4, 0, 4, 15), fill=LIGHT); d.rectangle((6, 0, 9, 15), fill=CORE)
        d.line((11, 0, 11, 15), fill=EDGE)
    else:
        if mask & 1: d.line((4, 0, 4, 4), fill=LIGHT)
        if mask & 8: d.line((0, 4, 4, 4), fill=LIGHT)
        if mask & 2: d.line((11, 4, 15, 4), fill=LIGHT)
        if mask & 4: d.line((4, 11, 4, 15), fill=LIGHT)
        d.rectangle((6, 6, 9, 9), fill=CORE)
    return im

# Includes straight, 4 corners, four T junctions, cross and four end caps.
masks = [10, 5, 6, 12, 3, 9, 14, 11, 7, 13, 15, 1, 2, 4, 8]
atlas = Image.new('RGBA', (16 * len(masks), 16))
for i, mask in enumerate(masks): atlas.paste(module(mask), (16 * i, 0))
for size in (16, 32):
    sheet = atlas if size == 16 else atlas.resize((atlas.width*2, 32), Image.Resampling.NEAREST)
    sheet.save(OUT / f'wall_modules_{size}.png')
    ts = {'type':'tileset', 'version':'1.10', 'name':f'wall_modules_{size}', 'tilewidth':size,
          'tileheight':size, 'tilecount':len(masks), 'columns':len(masks),
          'image':f'wall_modules_{size}.png', 'imagewidth':sheet.width,
          'imageheight':sheet.height, 'margin':0, 'spacing':0}
    (OUT / f'wall_modules_{size}.tsj').write_text(json.dumps(ts, indent=2)+'\n')

# A 48x64px decorative staircase: separate sprite anchored at its base.
stair = Image.new('RGBA', (48, 64))
d = ImageDraw.Draw(stair)
d.rectangle((3, 1, 44, 61), fill='#0b101d', outline='#5b5260')
d.rectangle((8, 3, 39, 57), fill='#1a202e')
for y in range(5, 57, 6):
    d.rectangle((9, y, 38, y+3), fill='#46404a')
    d.line((9, y, 38, y), fill='#827481')
    d.line((9, y+3, 38, y+3), fill='#141a27')
for x in (4, 40):
    d.rectangle((x, 3, x+3, 60), fill='#49404a')
    d.line((x, 3, x, 60), fill='#877986')
    for y in (5, 55):
        d.rectangle((x-1, y, x+4, y+5), fill='#625261', outline='#171a27')
        d.line((x, y+1, x+3, y+1), fill='#9a8791')
stair.resize((96,128), Image.Resampling.NEAREST).save(OUT / 'staircase_32.png')
stair.save(OUT / 'staircase_16.png')

# 32x48px entry door, taller than the visible 31px character.
door=Image.new('RGBA',(32,48)); d=ImageDraw.Draw(door)
d.rectangle((1,0,30,47),fill='#101522',outline='#695767',width=2)
d.rectangle((4,3,27,45),fill='#3a303c',outline='#88737c')
d.rectangle((7,6,24,43),fill='#503942',outline='#201d2a')
for top,bottom in ((9,23),(26,40)):
    d.rectangle((9,top,22,bottom),fill='#392c39',outline='#241d29')
    d.line((10,top+1,21,top+1),fill='#79606a')
    d.line((10,top+2,10,bottom-1),fill='#634653')
d.rectangle((21,24,23,26),fill='#bd9c6f')
d.line((2,46,29,46),fill='#9a8791')
door.resize((64,96),Image.Resampling.NEAREST).save(OUT/'entry_door_32.png')
door.save(OUT/'entry_door_16.png')

path = ROOT / 'rooms/mansion_compare_640_pixel320_mana.tmj'
m = json.loads(path.read_text()); width=m['width']; first=6700
source='../architecture_320/wall_modules_32.tsj'
m['tilesets']=[t for t in m['tilesets'] if t['source'] != source]
m['tilesets'].append({'firstgid':first, 'source':source})
walls=next(l for l in m['layers'] if l['name']=='walls')['data']
def put(x,y,mask): walls[y*width+x] = first + masks.index(mask)
for x in range(width): put(x,19,10)
for x in (0,24,48,72,95):
    for y in range(3,19):
        if x not in (0,95) and y in (10,11): continue
        put(x,y,5)
    if x in (24,48,72):
        put(x,2,14)  # cap branching down from back wall
        put(x,9,1)   # doorway: both ends of partition are finished
        put(x,12,4)
        put(x,19,11)
    else:
        put(x,2,6 if x == 0 else 12)
        put(x,19,3 if x == 0 else 9)

def obj(i,name,x,y,w,h,typ='',props=()):
    return {'id':i,'name':name,'type':typ,'x':x,'y':y,'width':w,'height':h,
            'rotation':0,'visible':True,'properties':list(props)}
def prop(k,v): return {'name':k,'type':'string','value':v}
depth=next(l for l in m['layers'] if l['name']=='props_depth')['objects']
depth[:]=[o for o in depth if o['name']!='architectural_staircase']
entry=next(o for o in depth if o['name']=='entry_door')
entry.update(type='sprite',y=512,width=64,height=96,
             properties=[prop('sprite','architecture_320/entry_door_32.png')])
depth.append(obj(9700,'architectural_staircase',1408,104,96,128,'sprite',
                 [prop('sprite','architecture_320/staircase_32.png')]))
collision=next(l for l in m['layers'] if l['name']=='collision')['objects']
collision[:]=[o for o in collision if not o['name'].startswith('architectural ')]
for i,x in enumerate((768,1536,2304)):
    collision.append(obj(9710+i*2,'architectural doorway north '+str(i),x,256,32,64))
    collision.append(obj(9711+i*2,'architectural doorway south '+str(i),x,384,32,64))
collision.append(obj(9720,'architectural staircase base',1414,212,84,20))
m['nextobjectid']=max(m.get('nextobjectid',0),9721)
path.write_text(json.dumps(m,ensure_ascii=False,indent=2)+'\n')
print('Created wall modules and applied walls, doorways and staircase to mansion')
