#!/usr/bin/env python3
"""Make alternate moonlit sheets and a comparison map; originals stay intact."""
import copy
import json
from pathlib import Path
from PIL import Image

R=Path(__file__).resolve().parents[2]/'assets/exploration'
source=R/'third_party/dev_essentials'
out=R/'moonlit_furniture'
out.mkdir(exist_ok=True)

def moonlight(c):
    r,g,b,a=c
    if a<128: return (0,0,0,0)
    # Soft slate-blue illumination, while keeping enough original hue and value
    # to distinguish wood, upholstery and metal. No spatial filter or resample.
    lum=.2126*r+.7152*g+.0722*b
    return (min(255,round(.32*r+.55*lum+12)),
            min(255,round(.22*g+.70*lum+14)),
            min(255,round(.18*b+.90*lum+24)),255)

for name in ('modern','medieval'):
    im=Image.open(source/f'{name}.png').convert('RGBA')
    lut={p:moonlight(p) for p in set(im.getdata())}
    converted=Image.new('RGBA',im.size)
    converted.putdata([lut[p] for p in im.getdata()])
    converted.save(out/f'{name}_moonlit.png')
    ts=json.loads((source/f'{name}.tsj').read_text())
    ts['name']=f'dev_essentials_{name}_moonlit'
    ts['image']=f'{name}_moonlit.png'
    ts.pop('properties',None)  # sheet is already recoloured, avoid a second remap
    (out/f'{name}_moonlit.tsj').write_text(json.dumps(ts,indent=2)+'\n')

base=json.loads((R/'rooms/mansion_compact_320.tmj').read_text())
m=copy.deepcopy(base)
m['tilesets'] += [{'firstgid':2700,'source':'../moonlit_furniture/modern_moonlit.tsj'},
                  {'firstgid':3600,'source':'../moonlit_furniture/medieval_moonlit.tsj'}]
count=0
for layer in m['layers']:
    if layer['name']!='props_depth':continue
    for obj in layer['objects']:
        # Windows use the existing wall art; staircase and door have their own
        # already-cool sprites. Furniture keeps its exact source rectangle.
        if obj['type']!='atlas_sprite' or 'window' in obj['name']:continue
        for prop in obj.get('properties',[]):
            if prop['name']=='tileset_firstgid' and prop['value'] in (1,849):
                prop['value']={1:2700,849:3600}[prop['value']];count+=1
(R/'rooms/mansion_compact_night_320.tmj').write_text(json.dumps(m,ensure_ascii=False,indent=2)+'\n')
print(f'Created two moonlit sheets and recoloured {count} furniture/decor objects')
