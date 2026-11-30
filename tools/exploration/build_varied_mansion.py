#!/usr/bin/env python3
"""Create a separate connected 18x11 / 20x13 / 22x12 mansion from the current map."""
import copy
import json
from pathlib import Path
from PIL import Image,ImageDraw

ROOT=Path(__file__).resolve().parents[2]
R=ROOT/'assets/exploration/rooms'
base=json.loads((R/'mansion_compact_night_320.tmj').read_text())
m=copy.deepcopy(base)
oldw=base['width'];w,h=60,13
m['width']=w;m['height']=h
layers={l['name']:l for l in m['layers']}
oldlayers={l['name']:l for l in base['layers']}
# (old x, new x, new y, new width, new height) in tiles.
rooms=[(0,0,2,18,11),(20,18,0,20,13),(40,38,1,22,12)]
for layer in m['layers']:
    if layer['type']!='tilelayer':continue
    name=layer['name']; data=[0]*(w*h); old=oldlayers[name]['data']
    if name!='walls':
        for ox,nx,ny,rw,rh in rooms:
            for y in range(min(11,rh)):
                for x in range(min(20,rw)):
                    data[(ny+y)*w+nx+x]=old[y*oldw+ox+x]
            # The wider bedroom gets matching floor, not repeated props.
            if name=='floor':
                for y in range(rh):
                    for x in range(rw):
                        if not data[(ny+y)*w+nx+x]:data[(ny+y)*w+nx+x]=1236
    layer.update(width=w,height=h,data=data)
walls=layers['walls']['data']
def put(x,y,gid):walls[y*w+x]=gid
for ox,nx,ny,rw,rh in rooms:
    for y in range(3):
        for x in range(nx,nx+rw):
            put(x,ny+y,2500+(0 if y==0 else 4 if y==2 else (2 if x in (4,33,51) else 1)))
for x in range(w):put(x,12,2600)
for x,top in ((0,2),(18,0),(38,0),(59,1)):
    for y in range(top+3,12):
        if x in (18,38) and y in (7,8,9):continue
        put(x,y,2601)
    if x in (18,38):
        put(x,2 if x==18 else 1,2606);put(x,6,2611);put(x,10,2613);put(x,12,2607)
    else:put(x,top+2,2602 if x==0 else 2603);put(x,12,2604 if x==0 else 2605)
# The kitchen keeps a recessed work area, and the bedroom a framing pier.
for y in (5,6):put(2,y,2601)
put(2,5,2602);put(2,6,2611);put(3,5,2600)
for y in (4,5):put(58,y,2601)
put(58,5,2611)
for x in (2,3,36,37):put(x,11,2600)
put(2,11,2602);put(37,11,2603)

def move(o):
    x=o['x']
    if x<320:o['y']+=32
    elif x<640:o['x']-=32
    else:o['x']-=32;o['y']+=16
for name in ('props_depth','entities','triggers','spawns','lights'):
    for o in layers[name].get('objects',[]):move(o)
for o in layers['props_depth']['objects']:
    if o['name']=='bed':o['y']-=16
for o in layers['entities']['objects']:
    if o['name']=='bed_inspect':o['y']-=16
skip={'north','south','west','east','partition_320_upper','partition_320_lower','partition_640_upper','partition_640_lower'}
collision=layers['collision']['objects']
collision[:]=[o for o in collision if o['name'] not in skip]
for o in collision:
    name=o['name'];move(o)
    if name=='bedroom_pier':o['x']=928
    if name=='bed base':o['y']-=16
    if name=='entry_stepped_corner':o['y']=176
    if name=='kitchen_stepped_corner':o['y']=176
nextid=max(o['id'] for layer in m['layers'] for o in layer.get('objects',[]))+1
def wallobj(name,x,y,width,height):
    global nextid
    o={'id':nextid,'name':name,'type':'','x':x,'y':y,'width':width,'height':height,'rotation':0,'visible':True,'properties':[]};nextid+=1;return o
for args in [('north kitchen',0,32,288,48),('north hall',288,0,320,48),('north bedroom',608,16,352,48),
             ('south',0,192,960,16),('west',0,32,16,176),('east',944,16,16,192),
             ('kitchen hall upper',288,48,16,64),('kitchen hall lower',288,160,16,32),
             ('hall bedroom upper',608,48,16,64),('hall bedroom lower',608,160,16,32)]:
    collision.append(wallobj(*args))
# Reuse the ten animated silhouettes. Their patrol bounds are explicit Tiled
# properties in native 320px coordinates; each route avoids furniture bases.
original=json.loads((R/'mansion_compare_640_pixel320_mana.tmj').read_text())
source={o['name']:o for layer in original['layers'] if layer['name']=='entities'
        for o in layer['objects'] if o['name'].startswith('shadow_')}
routes=[('shadow_two_headed',40,70,88),('shadow_bat',165,205,88),
        ('shadow_lurker',40,70,132),('shadow_spider',218,240,132),
        ('shadow_wisp',370,420,88),('shadow_serpent',470,520,88),
        ('shadow_crawler',400,430,132),('shadow_horned_beast',650,690,108),
        ('shadow_blob',708,738,108),('shadow_antler_figure',884,908,132)]
def setprop(o,key,value):
    p=next((v for v in o['properties'] if v['name']==key),None)
    if p:p['value']=value
    else:o['properties'].append({'name':key,'type':'float' if isinstance(value,float) else 'int','value':value})
for name,lo,hi,y in routes:
    o=copy.deepcopy(source[name]);o.update(id=nextid,x=lo,y=y,width=32,height=32);nextid+=1
    setprop(o,'patrol_min_x',lo);setprop(o,'patrol_max_x',hi)
    speed=next(p['value'] for p in o['properties'] if p['name']=='patrol_speed')
    setprop(o,'patrol_speed',speed/2);setprop(o,'foot_width',12);setprop(o,'foot_height',6)
    setprop(o,'fade_near',24.0);setprop(o,'fade_far',72.0)
    layers['entities']['objects'].append(o)
m['nextobjectid']=nextid
(R/'mansion_varied_night_320.tmj').write_text(json.dumps(m,ensure_ascii=False,indent=2)+'\n')

im=Image.new('RGB',(960,270),'#0c1321');d=ImageDraw.Draw(im)
for x,y,width,height,title,dim in [(0,32,288,176,'KITCHEN','18 x 11'),(288,0,320,208,'ENTRANCE','20 x 13'),(608,16,352,192,'BEDROOM','22 x 12')]:
    d.rectangle((x+3,y+3,x+width-4,y+height-4),fill='#243246',outline='#9bb0c4',width=3)
    d.text((x+16,y+20),title,fill='#e8ded0');d.text((x+16,y+40),dim+' TILES',fill='#bbccda')
for x in (288,608):d.rectangle((x-5,112,x+5,158),fill='#e3b46d')
d.text((18,235),'320 x 180 VIEW  |  CONNECTED ROOMS  |  16px TILE',fill='#cbd3df')
im.save(ROOT/'docs/varied_mansion_plan.png')
print('Created varied-size mansion: 18x11, 20x13, 22x12 tiles')
