#!/usr/bin/env python3
"""Low-resolution variant keeps the map and uses the 320px surface grid."""
import json
import struct
import zlib
from pathlib import Path

root=Path(__file__).resolve().parents[1]/'assets/exploration'
old=json.loads((root/'rooms/mansion_compare_640_art.tmj').read_text())
new=json.loads((root/'rooms/mansion_compare_640_pixel320.tmj').read_text())
layers=lambda m:{l['name']:l for l in m['layers']}
a,b=layers(old),layers(new)
for name in ('floor','walls','collision','entities','triggers','spawns','lights'):
 assert a[name]==b[name],name
before={o['name']:o for o in a['props_depth']['objects']}
after={o['name']:o for o in b['props_depth']['objects']}
assert before.keys()==after.keys() and len(after)==31
changed=[o for o in after.values() if o['type']=='atlas_sprite' and any(p['name']=='tileset_firstgid' and p['value']>=169 for p in o['properties'])]
assert len(changed)==21
for o in changed:
 p={p['name']:p['value'] for p in o['properties']}
 assert o['width']%2==o['height']%2==0
 assert p['source_width']==o['width']*4 and p['source_height']==o['height']*4
 assert abs(o['x']+o['width']/2-before[o['name']]['x']-before[o['name']]['width']/2)<=0.5
data=(root/'furniture_art320/tiles.png').read_bytes();i=8;chunks=[]
while i<len(data):
 n=struct.unpack_from('>I',data,i)[0];kind=data[i+4:i+8]
 if kind==b'IDAT':chunks.append(data[i+8:i+8+n])
 i+=n+12
raw=zlib.decompress(b''.join(chunks));stride=256*4+1
for y in range(0,256,2):
 assert raw[y*stride]==raw[(y+1)*stride]==0
 for x in range(0,256,2):
  indices=[(y+dy)*stride+1+(x+dx)*4 for dy in (0,1) for dx in (0,1)]
  assert all(raw[t:t+4]==raw[indices[0]:indices[0]+4] for t in indices)
print('Redesigned furniture, map geometry and 2x2 pixel grid verified')
