#!/usr/bin/env python3
"""Draw original black/red shadow monsters on a stable 64px, 8-frame grid.
The supplied GIF is a visual reference; its frames are not redistributed.
"""
import importlib.util
import json
import math
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
R = HERE.parents[1] / 'assets/exploration'
args = sys.argv[:]; sys.argv = [sys.argv[0]]
spec = importlib.util.spec_from_file_location('monster_canvas', HERE/'generate_composition_assets.py')
a = importlib.util.module_from_spec(spec); spec.loader.exec_module(a); sys.argv = args
n, Canvas = a.n, a.Canvas
n.FORCE = True
# Original project palette: near-black silhouette, shaded edge, glowing eye.
for col in ('0d0b0c','1b1414','7a1f1f','e0423f'):
    n.C.append(tuple(bytes.fromhex(col)) + (255,))
BLACK, EDGE, RED, GLOW = range(len(n.C)-4, len(n.C))
OUT = R/'monsters'; OUT.mkdir(parents=True, exist_ok=True)
NAMES = ('two_headed', 'bat', 'lurker', 'spider', 'wisp', 'serpent', 'crawler', 'horned_beast', 'blob', 'antler_figure')

def frame(kind, f):
    c = Canvas(64,64); r = c.r; p = c.poly; e = c.oval
    wave = (0,1,2,1,0,-1,-2,-1)[f]; step = (0,2,4,2,0,-2,-4,-2)[f]
    def eye(x,y,w=5,h=4):
        r(x,y,w,h,RED); r(x+1,y+1,max(1,w-2),max(1,h-2),GLOW)
    if kind == 'two_headed':
        p([(14,49),(22,38),(24,23),(31,20),(37,27),(45,32),(51,43),(48,50)],BLACK)
        r(18,44,8,12,BLACK);r(39,43,8,13,BLACK);r(15+step,54,11,3,BLACK);r(38-step,54,11,3,BLACK)
        r(20,11+wave,15,14,BLACK);r(31,21+wave,5,14,BLACK);eye(28,15+wave)
        r(7,19-wave,16,13,BLACK);r(17,28-wave,6,13,BLACK);eye(13,22-wave)
        p([(14,44),(7,47),(3,52),(16,52),(24,48)],BLACK)
    elif kind == 'bat':
        e(32,31,10,9,BLACK);r(25,21,4,7,BLACK);r(35,21,4,7,BLACK)
        p([(24,29),(12,18-step),(4,23),(3,42),(10,36),(15,41),(20,35),(25,38)],BLACK)
        p([(40,29),(52,18-step),(60,23),(61,42),(54,36),(49,41),(44,35),(39,38)],BLACK)
        eye(29,29,7,6)
    elif kind == 'lurker':
        p([(5,49),(10,41+wave),(20,39),(24,34),(40,34),(46,40),(55,42),(60,49)],BLACK)
        r(6,49,52,4,BLACK);eye(22,44+wave,7,4);eye(39,44+wave,7,4)
    elif kind == 'spider':
        e(32,35+wave,15,13,BLACK)
        for side in (-1,1):
            for j in range(3):
                sx=32+side*11;ex=32+side*(22+j*2);y=30+j*5
                p([(sx,y),(sx+side*5,y-5+step//2),(ex,y-2+step//2),(ex+side*2,y+8),(ex,y+9),(ex-side*3,y+2),(sx,y+3)],BLACK)
        for x,y in ((26,29),(35,29),(22,36),(31,36),(40,36)):eye(x,y+wave,4,4)
    elif kind == 'wisp':
        e(32,28+wave,13,13,BLACK);p([(19,30),(15,45),(23,40),(28,50),(34,41),(40,48),(44,35)],BLACK)
        eye(27,24+wave,4,5);eye(36,24+wave,4,5)
    elif kind == 'serpent':
        for j in range(7):
            x=8+j*7;y=40+round(6*math.sin((j+f)*0.8));e(x,y,5,5,BLACK)
        e(53,29+wave,9,8,BLACK);r(52,34+wave,6,9,BLACK);eye(54,27+wave,6,5)
    elif kind == 'crawler':
        e(32,36+wave,17,14,BLACK);r(21,20+wave,22,18,BLACK)
        for x in (13,23,37,47):
            z=step if x in (13,37) else -step;r(x,42,6,10+z//2,BLACK);r(x-2,51+z//2,10,4,BLACK)
        r(25,11,3,13,BLACK);r(36,7,3,17,BLACK);eye(29,26+wave,6,5);eye(39,31+wave,7,6)
    elif kind == 'horned_beast':
        e(31,36,14,17,BLACK);r(18,42,27,10,BLACK)
        for x in (20,38):r(x,47,7,9,BLACK);r(x+(step//2 if x==20 else -step//2),54,10,3,BLACK)
        p([(23,24),(14,11),(13,5),(18,9),(26,20)],BLACK);p([(37,24),(48,10),(50,4),(45,9),(34,20)],BLACK)
        eye(21,27+wave,5,4);eye(36,27+wave,5,4);eye(28,36,5,4)
    elif kind == 'blob':
        e(32,42+wave,15,12,BLACK);r(19,35+wave,26,16,BLACK);r(21,49,7,7,BLACK);r(37,49,7,7,BLACK)
        eye(28,35+wave,10,9);eye(42,40+wave,4,4)
    elif kind == 'antler_figure':
        e(32,20+wave,8,8,BLACK);r(28,27,8,16,BLACK);r(22,38,20,6,BLACK)
        p([(28,19),(21,14),(16,7),(12,6),(15,13),(22,21)],BLACK);p([(36,19),(43,14),(48,7),(52,6),(49,13),(42,21)],BLACK)
        for side in (-1,1):
            p([(32+side*6,29),(32+side*15,31),(32+side*18,43),(32+side*20,49),(32+side*15,50),(32+side*12,38),(32+side*5,36)],BLACK)
            p([(32+side*3,42),(32+side*8,43),(32+side*(9+step//2),55),(32+side*14,57),(32+side*14,60),(32+side*5,59),(32+side*4,49)],BLACK)
        eye(25,17+wave,5,4);eye(35,17+wave,5,4)
    return c

for kind in NAMES:
    sheet = Canvas(64*8,64)
    for f in range(8):
        c = frame(kind,f)
        for y in range(64):sheet.p[y*sheet.w+f*64:y*sheet.w+(f+1)*64]=c.p[y*64:(y+1)*64]
    n.png(OUT/(kind+'.png'),sheet.w,sheet.h,sheet.p)

mapfile=R/'rooms/mansion_compare_640_refined.tmj'
m=json.loads(mapfile.read_text()); layers={x['name']:x for x in m['layers']}
entities=layers['entities']['objects']; entities[:]=[o for o in entities if not o.get('name','').startswith('shadow_')]
collisions=layers['collision']['objects']
# Monsters are intangible ambience for now. Patrol's 24x12 feet remain outside
# obstacles; paths do not use entrance openings and therefore do not block traversal.
def clear(x,y):
    fx,fy=x+20,y+52
    return all(not (fx<o['x']+o['width'] and fx+24>o['x'] and fy<o['y']+o['height'] and fy+12>o['y']) for o in collisions)
def pick(room,lane,offset):
    left=room*768+56; right=(room+1)*768-120; y=lane-64
    candidates=[]
    for x in range(left,right-100,8):
        if all(clear(v,y) for v in range(x,x+101,4)):
            candidates.append(x)
    if not candidates: raise RuntimeError(f'no clear patrol in room {room}, y={lane}')
    x=candidates[min(len(candidates)-1,round((len(candidates)-1)*offset))]
    return x,x+100,y

def prop(k,v): return dict(name=k,type='bool' if isinstance(v,bool) else 'float' if isinstance(v,float) else 'int' if isinstance(v,int) else 'string',value=v)
# kitchen, entry, corridor and bedroom; lane differences prevent clumping.
placements=[(0,272,.15),(0,408,.72),(0,552,.35),(1,272,.12),(1,408,.72),(2,272,.25),(2,408,.68),(3,272,.1),(3,408,.52),(3,552,.83)]
for index,(kind,(room,lane,offset)) in enumerate(zip(NAMES,placements)):
    lo,hi,y=pick(room,lane,offset); speed=18.0+(index%4)*4
    props=dict(sprite=f'monsters/{kind}.png',frame_width=64,frame_height=64,frames=8,fps=5.0,foot_width=24,foot_height=12,solid=False,patrol_min_x=lo,patrol_max_x=hi,patrol_speed=speed,patrol_phase=float(index%3)*0.6)
    entities.append(dict(id=810+index,name='shadow_'+kind,type='character',x=lo,y=y,width=64,height=64,rotation=0,visible=True,properties=[prop(k,v) for k,v in props.items()]))
m['nextobjectid']=max(m.get('nextobjectid',0),820)
mapfile.write_text(json.dumps(m,ensure_ascii=False,indent=2)+'\n')
print(f'Created {len(NAMES)} native 8-frame monster sheets and patrol routes across four rooms')
