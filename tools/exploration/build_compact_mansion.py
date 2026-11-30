#!/usr/bin/env python3
"""Build a compact connected mansion from the existing 320px bedroom assets."""
import copy
import json
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT=Path(__file__).resolve().parents[2]
R=ROOT/'assets/exploration'
bed=json.loads((R/'rooms/mansion_essentials_bedroom.tmj').read_text())
W,H=60,11
under=[1236]*(W*H); wall=[0]*(W*H)
def put(data,x,y,gid): data[y*W+x]=gid
for room in range(3):
    for y in range(3):
        for x in range(room*20,(room+1)*20):
            put(wall,x,y,2500+(0 if y==0 else 4 if y==2 else (2 if x in (4,35,55) else 1)))
    # Each rug stays away from the cross-room path at y=96..144.
    for y in range(6,9):
        for x in range(room*20+7,room*20+13): put(under,x,y,1770)
# New wall module IDs: horizontal=0, vertical=1, corners 2..5, endcaps 11..14.
for x in range(W): put(wall,x,10,2600)
for x in (0,20,40,59):
    for y in range(3,10):
        if x in (20,40) and y in (6,7,8): continue
        put(wall,x,y,2601)
    if x in (20,40): put(wall,x,5,2611);put(wall,x,9,2613)
    put(wall,x,2,2606 if x in (20,40) else (2602 if x==0 else 2603))
    put(wall,x,10,2607 if x in (20,40) else (2604 if x==0 else 2605))
# A masonry return gives the kitchen a recessed counter alcove; a corner pier
# frames the bedroom without blocking either opening.
for x in (2,3): put(wall,x,3,2600)
for y in (3,4): put(wall,2,y,2601)
put(wall,2,3,2602);put(wall,2,4,2611)
for y in (3,4): put(wall,58,y,2601)
put(wall,58,4,2611)
# Two stepped lower corners make the kitchen and hall footprints asymmetric.
for x in (2,3,38,39): put(wall,x,9,2600)
put(wall,2,9,2602);put(wall,39,9,2603)

layers=[]
def tl(name,data): layers.append({'id':len(layers)+1,'name':name,'type':'tilelayer','width':W,'height':H,'x':0,'y':0,'visible':True,'opacity':1,'data':data})
def ol(name,objs): layers.append({'id':len(layers)+1,'name':name,'type':'objectgroup','x':0,'y':0,'visible':True,'opacity':1,'objects':objs,'draworder':'topdown'})
def p(k,v): return {'name':k,'type':'bool' if isinstance(v,bool) else 'float' if isinstance(v,float) else 'int' if isinstance(v,int) else 'string','value':v}
nextid=1
def obj(name,x,y,w=0,h=0,typ='',**kwargs):
    global nextid
    o={'id':nextid,'name':name,'type':typ,'x':x,'y':y,'width':w,'height':h,'rotation':0,'visible':True,'properties':[p(k,v) for k,v in kwargs.items()]};nextid+=1;return o
def art(name,kind,sx,sy,w,h,x,y): return obj(name,x,y,w,h,'atlas_sprite',tileset_firstgid=1 if kind=='modern' else 849,source_x=sx,source_y=sy,source_width=w,source_height=h)
def sprite(name,path,x,y,w,h): return obj(name,x,y,w,h,'sprite',sprite=path)
visuals=[
 # Kitchen: cooking alcove, storage, communal table and chairs.
 art('kitchen_cupboard','medieval',256,64,32,32,52,48),
 art('kitchen_oven','medieval',176,100,32,28,95,52),
 art('kitchen_counter','medieval',240,128,64,32,132,48),
 art('kitchen_shelf','medieval',320,96,48,32,204,48),
 art('kitchen_window','modern',656,16,32,32,248,8),
 art('kitchen_table','medieval',245,179,37,28,132,120),
 art('kitchen_chair_left','medieval',466,183,12,24,112,123),
 art('kitchen_chair_right','medieval',514,183,12,24,181,123),
 art('kitchen_vase','modern',401,11,30,26,252,131),
 # Entry: stair and door frame the seating area, leaving a clear central route.
 sprite('entry_stairs','architecture_320/staircase_16.png',340,47,48,64),
 art('entry_mirror','modern',704,64,16,48,410,1),
 art('entry_window','modern',656,16,32,32,470,6),
 art('entry_cabinet','medieval',320,96,48,32,548,48),
 art('entry_sofa','modern',243,186,42,22,402,137),
 art('entry_table','medieval',245,179,37,28,486,132),
 art('entry_chair','medieval',466,183,12,24,535,133),
 sprite('entry_door','architecture_320/entry_door_16.png',596,0,32,48),
]
# Preserve the furnishings from the approved bedroom, shifted as a group. Its
# old exterior door is omitted because the room now connects to the hall.
for o in next(l for l in bed['layers'] if l['name']=='props_depth')['objects']:
    if o['name']=='entry_door': continue
    q=copy.deepcopy(o);q['id']=nextid;nextid+=1;q['x']+=640;visuals.append(q)
tl('floor',under);tl('walls',wall);tl('props_back',[0]*(W*H));ol('props_depth',visuals)
tl('props_front',[0]*(W*H));tl('overhead',[0]*(W*H))
collision=[obj('north',0,0,960,48),obj('south',0,160,960,16),obj('west',0,0,16,176),obj('east',944,0,16,176)]
for x in (320,640):
    collision += [obj(f'partition_{x}_upper',x,48,16,48),obj(f'partition_{x}_lower',x,144,16,16)]
collision += [obj('kitchen_alcove',32,48,32,28),obj('bedroom_pier',928,48,16,32),
              obj('kitchen_stepped_corner',32,144,32,16),obj('entry_stepped_corner',608,144,32,16)]
for name,x,y,w,h in [
 ('kitchen_cupboard',56,74,24,6),('kitchen_oven',99,74,24,6),('kitchen_counter',136,74,56,6),('kitchen_shelf',208,74,40,6),
 ('kitchen_table',136,142,29,6),('kitchen_chair_left',113,142,10,5),('kitchen_chair_right',182,142,10,5),
 ('entry_stairs',343,103,42,8),('entry_cabinet',552,74,40,6),('entry_sofa',406,153,34,6),('entry_table',490,153,29,6),('entry_chair',536,152,10,5),
 ('bed',660,96,32,7),('dresser',716,72,24,6),('cabinet',900,72,40,6),('sofa',868,120,34,6),('table',780,141,29,6),('chair_left',753,142,10,5),('chair_right',833,142,10,5),('fireplace',835,80,26,6)]:
    collision.append(obj(name+' base',x,y,w,h))
ol('collision',collision)
girl=copy.deepcopy(next(o for l in bed['layers'] if l['name']=='entities' for o in l['objects'] if o['name']=='redhead'));girl['id']=nextid;nextid+=1;girl['x']+=640
girl['properties'].append(p('dialogue',json.dumps([
    {'text':'Макс, ты тоже слышал этот звук?','portrait':'art/hoshi/pixel-full/poses/01-point-at-viewer.png'},
    {'text':'Здесь слишком тихо. Держись рядом.','portrait':'art/hoshi/pixel-full/poses/02-crossed-arms.png'},
    {'text':'Давай осмотрим особняк вместе.','portrait':'art/hoshi/pixel-full/poses/05-casual-presentation.png'},
],ensure_ascii=False)))
entities=[girl,obj('kitchen_inspect',98,65,24,20,'inspect',interaction_distance=24,message='The stove is cold.'),obj('entry_inspect',548,60,48,20,'inspect',interaction_distance=24,message='Dust covers the shelves.'),obj('bed_inspect',656,76,48,25,'inspect',interaction_distance=24,message='Someone once slept here.')]
ol('entities',entities);ol('triggers',[])
ol('spawns',[obj('start',480,118),obj('kitchen',160,110),obj('bedroom',800,105)])
ol('lights',[obj('entry_moon',486,44,color='#9fb7c9',radius=55,intensity=0.25,enabled=True),obj('bedroom_moon',812,44,color='#9fb7c9',radius=55,intensity=0.3,enabled=True),obj('bedroom_fire',848,83,color='#e0a457',radius=28,intensity=0.18,enabled=True)])
m={'type':'map','version':'1.10','tiledversion':'1.10.2','orientation':'orthogonal','renderorder':'right-down','width':W,'height':H,'tilewidth':16,'tileheight':16,'infinite':False,'nextlayerid':len(layers)+1,'nextobjectid':nextid,'layers':layers,'tilesets':copy.deepcopy(bed['tilesets']),'properties':copy.deepcopy(bed['properties'])}
m['tilesets'] += [{'firstgid':2600,'source':'../architecture_320/wall_modules_16.tsj'}]
(R/'rooms/mansion_compact_320.tmj').write_text(json.dumps(m,ensure_ascii=False,indent=2)+'\n')

# Explicit schematic, not a screenshot or a substitute for the editable map.
im=Image.new('RGB',(960,260),'#0d1320');d=ImageDraw.Draw(im)
font=ImageFont.load_default()
for i,(title,subtitle) in enumerate((('KITCHEN','alcove / counter / table'),('ENTRANCE','stairs / seating / front door'),('BEDROOM','bed / fireplace / Hoshi'))):
    x=i*320;d.rectangle((x+4,30,x+316,205),fill=('#202c3b' if i!=1 else '#253043'),outline='#99a9b5',width=3)
    d.text((x+20,48),title,font=font,fill='#d8d1c2');d.text((x+20,70),subtitle,font=font,fill='#b4c1cc')
    d.text((x+20,172),'~320 x 176 px',font=font,fill='#a8b7c8')
for x in (320,640): d.rectangle((x-5,118,x+5,158),fill='#e0a457')
d.text((18,225),'COMPACT MANSION  |  320 x 180 VIEW  |  CONNECTED ROOMS',font=font,fill='#cbd3df')
(ROOT/'docs').mkdir(exist_ok=True)
im.save(ROOT/'docs/compact_mansion_plan.png')
print('Created compact connected mansion and room plan')
