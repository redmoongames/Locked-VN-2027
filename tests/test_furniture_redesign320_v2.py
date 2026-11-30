#!/usr/bin/env python3
"""Second pass keeps room connectivity and moves seating with its collider."""
import json
from pathlib import Path
root=Path(__file__).resolve().parents[1]/'assets/exploration'
old=json.loads((root/'rooms/mansion_compare_640_pixel320.tmj').read_text())
new=json.loads((root/'rooms/mansion_compare_640_pixel320_v2.tmj').read_text())
layers=lambda m:{l['name']:l for l in m['layers']}
a,b=layers(old),layers(new)
for name in ('floor','walls','entities','triggers','spawns','lights'):
 assert a[name]==b[name],name
before={o['name']:o for o in a['props_depth']['objects']};after={o['name']:o for o in b['props_depth']['objects']}
assert before.keys()==after.keys() and len(after)==31
for name in ('entry_sofa','entry_chair'):
 o=after[name];old_bottom=before[name]['y']+before[name]['height']
 assert o['y']+o['height']==old_bottom+48,name
 c=next(c for c in b['collision']['objects'] if c['name']==name+' base')
 assert c['y']==o['y']+o['height']-8 and c['width']==o['width']-8,name
for o in after.values():
 p={v['name']:v['value'] for v in o.get('properties',[])}
 if p.get('tileset_firstgid')==5000:
  assert p['source_width']==o['width']*4 and p['source_height']==o['height']*4
  assert o['width']%2==0 and o['height']%2==0
assert new['tilesets'][0]['source']=='../furniture_art320_v2/tiles.tsj'
print('Second iteration preserves rooms and patrols and moves the furniture bases')
