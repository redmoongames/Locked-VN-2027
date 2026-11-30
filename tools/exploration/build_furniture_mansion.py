#!/usr/bin/env python3
"""Shrink the entry to 10x6 and mark movable furniture in a separate map."""
import copy
import json
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'assets/exploration/rooms'
m=json.loads((R/'mansion_varied_night_320.tmj').read_text())
oldw=60;w,h=50,13;m['width']=w
layers={l['name']:l for l in m['layers']}
for l in m['layers']:
    if l['type']!='tilelayer':continue
    old=l['data'];data=[]
    for y in range(h):data+=old[y*oldw:y*oldw+28]+old[y*oldw+38:y*oldw+60]
    l['width']=w;l['data']=data
    # The compact entry exists only between y=80 and y=176.
    for y in range(h):
        for x in range(18,28):
            if y<5 or y>10:data[y*w+x]=0
walls=layers['walls']['data'];floor=layers['floor']['data']
def put(x,y,g):walls[y*w+x]=g
for x in range(18,28):
    floor[5*w+x]=1236;floor[6*w+x]=1236
    put(x,5,2500);put(x,6,2504);put(x,10,2600)
for x in (18,28):
    for y in (5,6,7,10,11):put(x,y,2601)
    for y in (8,9):put(x,y,0)
    put(x,7,2611);put(x,10,2613)
# A narrow passage through both doorways, with an explicit finished bottom wall.
for o in layers['props_depth']['objects']:
    if o['x']>=608:o['x']-=160
for l in ('entities','spawns','lights'):
    for o in layers[l]['objects']:
        if o['x']>=608:
            o['x']-=160
            for p in o.get('properties',[]):
                if p['name'] in ('patrol_min_x','patrol_max_x'):p['value']-=160
relocate={
 'entry_stairs':(296,80),'entry_mirror':(348,80),'entry_window':(480,22),
 'entry_cabinet':(370,80),'entry_door':(416,80),
 'entry_sofa':(18,140),'entry_table':(66,140),'entry_chair':(106,130),
}
delta={}
for o in layers['props_depth']['objects']:
    if o['name'] in relocate:
        nx,ny=relocate[o['name']];delta[o['name']]=(nx-o['x'],ny-o['y']);o['x']=nx;o['y']=ny
    movable=o['type'] in ('atlas_sprite','sprite') and not any(s in o['name'] for s in ('window','painting','mirror','door','stairs'))
    if movable:o['properties'].append({'name':'movable','type':'bool','value':True})
    linked={'entry_cabinet':'entry_inspect','kitchen_oven':'kitchen_inspect'}.get(o['name'])
    if linked:o['properties'].append({'name':'linked_entity','type':'string','value':linked})
collision=layers['collision']['objects']
remove={'north hall','north bedroom','south','east','kitchen hall upper','kitchen hall lower','hall bedroom upper','hall bedroom lower','entry_stepped_corner'}
collision[:]=[o for o in collision if o['name'] not in remove]
for o in collision:
    if o['x']>=608:o['x']-=160
    if o['name'].endswith(' base') and o['name'][:-5] in delta:
        dx,dy=delta[o['name'][:-5]];o['x']+=dx;o['y']+=dy
    if o['name']=='bedroom_pier':o['x']=768
nextid=max(o['id'] for layer in m['layers'] for o in layer.get('objects',[]))+1
def add(name,x,y,width,height):
    global nextid
    collision.append({'id':nextid,'name':name,'type':'','x':x,'y':y,'width':width,'height':height,'rotation':0,'visible':True,'properties':[]});nextid+=1
for args in [('north hall',288,80,160,32),('north bedroom',448,16,352,48),
             ('south kitchen',0,192,288,16),('south hall',288,160,160,16),('south bedroom',448,192,352,16),('east',784,16,16,192),
             ('kitchen hall upper',288,80,16,48),('kitchen hall lower',288,160,16,32),
             ('hall bedroom upper',448,48,16,80),('hall bedroom lower',448,160,16,32)]:add(*args)
# Align inspect hotspot with the moved cupboard.
for o in layers['entities']['objects']:
    if o['name']=='entry_inspect':
        dx,dy=delta['entry_cabinet'];o['x']+=dx;o['y']+=dy
    if o['name']=='shadow_wisp':
        o.update(x=350,y=96)
        for p in o['properties']:
            if p['name']=='patrol_min_x':p['value']=350
            if p['name']=='patrol_max_x':p['value']=370
    if o['name']=='shadow_lurker':o['y']=120
    if o['name'] in ('shadow_serpent','shadow_crawler'):
        lo,hi,y=(500,530,108) if o['name']=='shadow_serpent' else (700,720,132)
        o.update(x=lo,y=y)
        for p in o['properties']:
            if p['name']=='patrol_min_x':p['value']=lo
            if p['name']=='patrol_max_x':p['value']=hi
for o in layers['spawns']['objects']:
    if o['name']=='start':o.update(x=368,y=150)
for o in layers['lights']['objects']:
    if o['name']=='entry_moon':o.update(x=360,y=110)
# This checked-in snapshot was arranged by the player. Preserve every chosen
# position while moving the corresponding collision and inspection hotspots.
layout=R.parent/'layouts/mansion_furniture_user.json'
if layout.exists():
    saved=json.loads(layout.read_text())
    if saved.get('map')!='mansion_furniture_320':raise ValueError('layout belongs to another map')
    by_name={o['name']:o for o in layers['props_depth']['objects']}
    for name,pos in saved['objects'].items():
        o=by_name[name];dx=pos['x']-o['x'];dy=pos['y']-o['y']
        o['x']=pos['x'];o['y']=pos['y']
        for c in collision:
            if c['name']==name+' base':c['x']+=dx;c['y']+=dy
        linked=next((p['value'] for p in o['properties'] if p['name']=='linked_entity'),name+'_inspect')
        for entity in layers['entities']['objects']:
            if entity['name']==linked:entity['x']+=dx;entity['y']+=dy
# Marie stands in the left room. Her anchor and collider match the existing
# Mana Seed characters; the sprite is a separate editable six-frame idle sheet.
mari={'id':nextid,'name':'mari','type':'character','x':88,'y':83,'width':64,'height':64,
      'rotation':0,'visible':True,'properties':[
       {'name':'sprite','type':'string','value':'characters/mari_idle.png'},
       {'name':'frame_width','type':'int','value':64},{'name':'frame_height','type':'int','value':64},
       {'name':'frames','type':'int','value':6},{'name':'fps','type':'float','value':3.0},
       {'name':'foot_width','type':'int','value':12},{'name':'foot_height','type':'int','value':8},
       {'name':'foot_offset','type':'int','value':-19},{'name':'depth_offset','type':'int','value':-19},
       {'name':'solid','type':'bool','value':True},{'name':'display_name','type':'string','value':'Мари'},
       {'name':'interaction_distance','type':'int','value':28},
       {'name':'dialogue','type':'string','value':json.dumps([
           {'text':'Хоши в соседней комнате? Как интересно.','portrait':'art/mari/game-portraits/cards.png'},
           {'text':'Передай ей: я пока присмотрю за кухней.','portrait':'art/mari/game-portraits/crossed-arms.png'},
           {'text':'И не позволяй ей заглядывать в мои карты.','portrait':'art/mari/game-portraits/thinking.png'},
       ],ensure_ascii=False)}]}
nextid+=1;layers['entities']['objects'].append(mari)
m['nextobjectid']=nextid
(R/'mansion_furniture_320.tmj').write_text(json.dumps(m,ensure_ascii=False,indent=2)+'\n')
print('Created 10x6 entry and tagged movable furniture')
