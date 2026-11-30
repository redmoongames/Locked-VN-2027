#!/usr/bin/env python3
"""Build a v2 variant from existing map and licensed local Pixel Lands atlas; never overwrites a map."""
import copy, json
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'assets/exploration';source=R/'rooms/mansion_v2_world.tmj';out=R/'rooms/mansion_v2_pixel_lands.tmj'
if out.exists():
 print('Existing map retained:',out);raise SystemExit(0)
m=json.loads(source.read_text());oldw=m['width'];neww=100;h=m['height'];m['width']=neww
m['tilesets'].append(dict(firstgid=65,source='../tilesets/pixel_lands_interiors.tsj'))
for l in m['layers']:
 if l['type']!='tilelayer':continue
 old=l['data'];data=[]
 for y in range(h):
  row=old[y*oldw:(y+1)*oldw]
  for x in range(oldw,neww):
   gid=0
   if l['name']=='floor':gid=1+(x+y)%2
   if l['name']=='walls':gid=(6 if y==0 else 7 if y==1 else 8 if y==2 else 26 if y==h-1 else 12 if x==neww-1 else 0)
   row.append(gid)
  if l['name']=='walls' and 8<=y<=13:row[75]=0
  data+=row
 l['data']=data;l['width']=neww
layers={l['name']:l for l in m['layers']}
# Source tile grid: 3x3 rug at x=80, y=80. Repeat center and preserve border.
floor=layers['floor']['data']
def rug(x0,y0,x1,y1):
 for y in range(y0,y1+1):
  for x in range(x0,x1+1):
   rr=0 if y==y0 else 2 if y==y1 else 1;cc=0 if x==x0 else 2 if x==x1 else 1
   floor[y*neww+x]=65+(5+rr)*16+(5+cc)
rug(6,8,23,14);rug(29,9,47,13);rug(78,9,97,14)
def prop(k,v):return dict(name=k,type='int',value=v)
def spr(i,name,x,y,sx,sy,w,h):
 return dict(id=i,name=name,type='atlas_sprite',x=x,y=y,width=w,height=h,rotation=0,visible=True,properties=[prop('tileset_firstgid',65),prop('source_x',sx),prop('source_y',sy),prop('source_width',w),prop('source_height',h)])
def col(i,name,x,y,w,h):return dict(id=i,name=name,type='',x=x,y=y,width=w,height=h,rotation=0,visible=True,properties=[])
l=layers['props_depth'];l['objects']=[o for o in l['objects'] if o['name'] not in ('entrance piano','piano bench','hall bench','hall bookcase')]
l['objects'] += [spr(120,'entry sofa',45,232,0,128,48,32),spr(121,'entry armchair',130,232,128,0,32,32),spr(122,'hall sofa',585,232,80,128,48,32),spr(123,'hall bookcase',710,0,160,128,32,48),spr(124,'kitchen plant',1100,96,224,96,16,32),spr(125,'double bed',1255,48,176,32,48,64),spr(126,'single bed',1330,48,224,32,32,64),spr(127,'bedroom bookshelf',1420,48,160,128,32,48),spr(128,'bedroom armchair',1480,232,128,0,32,32)]
cols=layers['collision']['objects'];cols[:]=[o for o in cols if o['name'] not in ('piano base','bench base','hall bench base','bookcase base')]
for o in cols:
 if o['name'] in ('north','south'):o['width']=neww*16
 if o['name']=='east':o['x']=(neww-1)*16
cols += [col(250,'bedroom divider upper',1200,48,16,80),col(251,'bedroom divider lower',1200,224,16,80),col(252,'entry sofa base',48,258,42,6),col(253,'entry armchair base',134,258,24,6),col(254,'hall sofa base',588,258,42,6),col(255,'hall bookcase base',713,42,26,6),col(256,'kitchen plant base',1103,122,10,6),col(257,'double bed base',1259,105,40,7),col(258,'single bed base',1334,105,24,7),col(259,'bedroom bookshelf base',1423,90,26,6),col(260,'bedroom armchair base',1484,258,24,6)]
entities=layers['entities']['objects']
for o in entities:
 if o['name']=='piano':o.update(name='entry sofa',x=45,y=232,width=48,height=32);o['properties']=[dict(name='message',type='string',value='An old sofa.'),dict(name='interaction_distance',type='int',value=24)]
layers['spawns']['objects'].append(dict(id=403,name='view_bedroom',type='',x=1430,y=144,width=0,height=0,rotation=0,visible=True,properties=[]))
m['nextobjectid']=max(m.get('nextobjectid',0),700)
out.write_text(json.dumps(m,ensure_ascii=False,indent=2)+'\n');print('Created map:',out)
