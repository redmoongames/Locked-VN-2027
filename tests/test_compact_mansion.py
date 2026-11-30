"""Check that all three furnished rooms are reachable with the player's feet."""
import json
from collections import deque
from pathlib import Path

root=Path(__file__).resolve().parents[1]
m=json.loads((root/'assets/exploration/rooms/mansion_compact_320.tmj').read_text())
assert (m['width'],m['height'],m['tilewidth'],m['tileheight'])==(60,11,16,16)
layers={layer['name']:layer for layer in m['layers']}
obstacles=layers['collision']['objects']
spawns={o['name']:(int(o['x']),int(o['y'])) for o in layers['spawns']['objects']}
assert {'start','kitchen','bedroom'} <= spawns.keys()
def open_at(x,y):
    # Same 12x8 foot box used by the game, positioned at the foot centre.
    a,b,c,d=x-6,y-8,x+6,y
    return all(not (a<o['x']+o['width'] and c>o['x'] and b<o['y']+o['height'] and d>o['y']) for o in obstacles)
q=deque([spawns['start']]);seen=set(q)
assert open_at(*q[0])
while q:
    x,y=q.popleft()
    for dx,dy in ((2,0),(-2,0),(0,2),(0,-2)):
        z=(x+dx,y+dy)
        if 0<=z[0]<960 and 0<=z[1]<176 and z not in seen and open_at(*z):seen.add(z);q.append(z)
for name in ('kitchen','bedroom'):
    x,y=spawns[name]
    assert any(abs(x-a)<=2 and abs(y-b)<=2 for a,b in seen),f'{name} unreachable'
print('Compact mansion: all three room spawns are reachable')
