"""Exercise autosave/reload and verify compact-room routes with real foot boxes."""
import json
import os
import subprocess
import struct
import sys
import tempfile
from collections import deque
from pathlib import Path
root=Path(__file__).resolve().parents[1]
m=json.loads((root/'assets/exploration/rooms/mansion_furniture_320.tmj').read_text())
assert (m['width'],m['height'],m['tilewidth'])==(50,13,16)
layers={l['name']:l for l in m['layers']}; objects=layers['collision']['objects']
mari=next(o for o in layers['entities']['objects'] if o['name']=='mari')
mp={p['name']:p['value'] for p in mari['properties']}
assert mari['x']<288 and mari['type']=='character' and (mp['frames'],mp['frame_width'],mp['frame_height'])==(6,64,64)
assert mp['display_name']=='Мари'
lines=json.loads(mp['dialogue']);assert len(lines)>=2 and len({line['portrait'] for line in lines})>=2
assert all((root/'assets'/line['portrait']).is_file() for line in lines)
sprite=root/'assets/exploration'/mp['sprite'];assert struct.unpack_from('>II',sprite.read_bytes(),16)==(384,64)
mx=mari['x']+mari['width']/2;my=mari['y']+mari['height']+mp['foot_offset']
assert all(not(mx-6<o['x']+o['width'] and mx+6>o['x'] and my-8<o['y']+o['height'] and my>o['y']) for o in objects),'Marie intersects furniture or a wall'
snapshot=json.loads((root/'assets/exploration/layouts/mansion_furniture_user.json').read_text())
furniture={o['name']:o for o in layers['props_depth']['objects']}
for name,pos in snapshot['objects'].items():
 assert furniture[name]['x']==pos['x'] and furniture[name]['y']==pos['y'],name
monsters=[o for o in layers['entities']['objects'] if o['name'].startswith('shadow_')]
assert len(monsters)==10
for monster in monsters:
 p={v['name']:v['value'] for v in monster['properties']}
 for x in range(p['patrol_min_x'],p['patrol_max_x']+1):
  a,b,c,d=x+10,monster['y']+26,x+22,monster['y']+32
  assert all(not(a<o['x']+o['width'] and c>o['x'] and b<o['y']+o['height'] and d>o['y']) for o in objects),monster['name']
def get(name):return next(o for o in objects if o['name']==name)
assert (get('north hall')['width'],get('south hall')['y']+get('south hall')['height']-get('north hall')['y'])==(160,96)
spawn={o['name']:(int(o['x']),int(o['y'])) for o in layers['spawns']['objects']}
def free(x,y):
 a,b,c,d=x-6,y-8,x+6,y
 return all(not(a<o['x']+o['width'] and c>o['x'] and b<o['y']+o['height'] and d>o['y']) for o in objects)
q=deque([spawn['start']]);seen=set(q);assert free(*q[0])
while q:
 x,y=q.popleft()
 for dx,dy in ((2,0),(-2,0),(0,2),(0,-2)):
  z=x+dx,y+dy
  if 0<=z[0]<800 and 0<=z[1]<208 and z not in seen and free(*z):seen.add(z);q.append(z)
for name in ('kitchen','bedroom'):
 x,y=spawn[name];assert any(abs(x-a)<=2 and abs(y-b)<=2 for a,b in seen),name
with tempfile.TemporaryDirectory(prefix='locked-furniture-') as tmp:
 path=Path(tmp)/'layout.json';env=dict(os.environ,VZ_FURNITURE_LAYOUT=str(path),VZ_ASSETS=str(root/'assets'),SDL_VIDEODRIVER='dummy',SDL_RENDER_DRIVER='software')
 subprocess.run([sys.argv[1],'--furniture-layout-test'],env=env,check=True)
 saved=json.loads(path.read_text());assert saved['map']=='mansion_furniture_320' and 'kitchen_table' in saved['objects']
print('Furniture autosave, reload, collision and compact-room routes verified')
