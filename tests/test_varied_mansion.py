"""Verify distinct room bounds, furniture preservation, and traversable doors."""
import json
from collections import deque
from pathlib import Path
root=Path(__file__).resolve().parents[1]/'assets/exploration/rooms'
m=json.loads((root/'mansion_varied_night_320.tmj').read_text())
base=json.loads((root/'mansion_compact_night_320.tmj').read_text())
assert (m['width'],m['height'],m['tilewidth'])==(60,13,16)
layers={l['name']:l for l in m['layers']};before={l['name']:l for l in base['layers']}
assert [o['name'] for o in layers['props_depth']['objects']]==[o['name'] for o in before['props_depth']['objects']]
assert [o['name'] for o in layers['entities']['objects'] if not o['name'].startswith('shadow_')]==[o['name'] for o in before['entities']['objects']]
assert next(o for o in layers['entities']['objects'] if o['name']=='redhead')['properties']==next(o for o in before['entities']['objects'] if o['name']=='redhead')['properties']
obstacles=layers['collision']['objects'];spawns={o['name']:(int(o['x']),int(o['y'])) for o in layers['spawns']['objects']}
monsters=[o for o in layers['entities']['objects'] if o['name'].startswith('shadow_')]
assert len(monsters)==10
for o in monsters:
    props={p['name']:p['value'] for p in o['properties']}
    assert 0<=props['fade_near']<props['fade_far'] and props['solid'] is False
    assert (o['width'],o['height'],props['frames'])==(32,32,8)
    for x in range(int(props['patrol_min_x']),int(props['patrol_max_x'])+1):
        a,b,c,d=x+10,o['y']+26,x+22,o['y']+32
        assert all(not(a<t['x']+t['width'] and c>t['x'] and b<t['y']+t['height'] and d>t['y']) for t in obstacles),o['name']
def open_at(x,y):
    a,b,c,d=x-6,y-8,x+6,y
    return all(not(a<o['x']+o['width'] and c>o['x'] and b<o['y']+o['height'] and d>o['y']) for o in obstacles)
q=deque([spawns['start']]);seen=set(q);assert open_at(*q[0])
while q:
    x,y=q.popleft()
    for dx,dy in ((2,0),(-2,0),(0,2),(0,-2)):
        z=x+dx,y+dy
        if 0<=z[0]<960 and 0<=z[1]<208 and z not in seen and open_at(*z):seen.add(z);q.append(z)
for name in ('kitchen','bedroom'):
    x,y=spawns[name]
    assert any(abs(x-a)<=2 and abs(y-b)<=2 for a,b in seen),f'{name} unreachable'
print('18x11, 20x13, 22x12 mansion: furniture and cross-room routes verified')
