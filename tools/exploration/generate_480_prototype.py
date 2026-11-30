#!/usr/bin/env python3
"""Create a 480x270 composition study. Existing files and maps are preserved."""
import importlib.util, json, sys
from pathlib import Path
args=sys.argv[:];sys.argv=[sys.argv[0]]
spec=importlib.util.spec_from_file_location('comp',Path(__file__).with_name('generate_composition_assets.py'));c=importlib.util.module_from_spec(spec);spec.loader.exec_module(c)
sys.argv=args;n=c.n;n.FORCE=False;R=n.R;Canvas=c.Canvas;T=n.T
# Native 16px tile atlas. Palette is shared with mansion_night.gpl.
p=[T]*(128*64)
def tile(i,x,y,w,h,color):n.rect(p,128,(i%8)*16+x,(i//8)*16+y,w,h,color)
for i in range(32):
 if i<4:
  tile(i,0,0,16,16,3)
  for y in (0,4,8,12):tile(i,0,y,16,1,2);tile(i,((y//4+i)%2)*8,y,1,4,2)
 elif i in (4,5,6):
  tile(i,0,0,16,16,1 if i!=5 else 2);tile(i,0,1,16,2,4);tile(i,0,13,16,2,5)
  if i==5:tile(i,2,4,1,9,4);tile(i,13,4,1,9,4)
 elif i in (7,8,9):
  tile(i,0,0,16,16,11);tile(i,0,0,16,2,13)
 elif i in (10,11):
  tile(i,0,0,16,16,0);tile(i,2,1,12,15,4);tile(i,4,3,8,13,1 if i==10 else 3)
  if i==11:tile(i,10,9,1,2,29)
 elif i in range(16,25):
  tile(i,0,0,16,16,11);k=i-16;row=k//3;col=k%3
  if row==0:tile(i,0,0,16,2,13);tile(i,0,3,16,1,14)
  if row==2:tile(i,0,14,16,2,13);tile(i,0,12,16,1,14)
  if col==0:tile(i,0,0,2,16,13);tile(i,3,0,1,16,14)
  if col==2:tile(i,14,0,2,16,13);tile(i,12,0,1,16,14)
 elif i==25:
  tile(i,2,5,4,4,29);tile(i,3,6,2,2,0);tile(i,6,6,7,1,29);tile(i,11,7,1,2,29)
n.png(R/'tilesets/mansion_480.png',128,64,p)
n.save(R/'tilesets/mansion_480.tsj',(json.dumps(dict(type='tileset',version='1.10',name='mansion_480',tilewidth=16,tileheight=16,tilecount=32,columns=8,image='mansion_480.png',imagewidth=128,imageheight=64,margin=0,spacing=0),indent=2)+'\n').encode())
def out(a,name):n.png(R/'objects'/('480_'+name+'.png'),a.w,a.h,a.p)
a=Canvas(32,48);a.r(1,0,30,45,0);a.r(3,2,26,42,5);a.r(6,4,20,36,2);a.r(8,5,16,34,4);a.oval(20,12,3,3,8);a.r(15,4,2,37,1);a.r(6,20,20,2,1);a.r(6,31,20,2,1)
a.poly([(1,2),(7,3),(7,24),(3,40),(1,43)],12);a.poly([(31,2),(25,3),(25,24),(29,40),(31,43)],12);a.r(1,27,6,2,14);a.r(25,27,6,2,14);a.r(0,43,32,3,6);out(a,'window')
a=Canvas(24,32);a.oval(12,15,10,15,0);a.oval(12,15,8,13,29);a.oval(12,15,6,11,6);a.r(8,16,2,6,7);a.r(10,13,2,5,7);a.r(12,10,2,4,7);out(a,'mirror')
a=Canvas(48,32);a.r(2,10,44,3,0);a.r(4,8,40,3,6);a.r(4,13,40,10,1);a.r(6,14,17,7,4);a.r(25,14,17,7,4);a.r(14,17,2,1,29);a.r(32,17,2,1,29)
for x in (6,39):a.r(x,22,3,8,2);a.r(x+1,22,1,7,6)
a.r(8,6,6,2,28);a.r(10,2,2,4,27);a.r(10,0,2,2,30);out(a,'console')
a=Canvas(24,40);a.r(11,4,3,31,28);a.oval(12,3,2,3,29);a.r(4,10,16,2,28);a.r(3,7,2,4,28);a.r(19,7,2,4,28);a.poly([(10,34),(7,35),(3,39),(7,39),(12,36),(17,39),(21,39),(17,35),(13,34)],28);a.poly([(14,11),(18,12),(20,17),(19,28),(16,30),(14,25)],5);out(a,'coat')
a=Canvas(32,64);a.r(0,0,32,64,0);a.r(4,0,24,62,10);a.r(7,0,18,59,12)
for y in range(1,59,6):a.r(7,y,18,1,14);a.r(7,y+2,18,1,10)
for x in (1,28):a.r(x,1,3,59,6);a.oval(x+1,5,2,3,7);a.oval(x+1,55,2,3,7)
out(a,'stairs')
a=Canvas(32,32);a.r(3,4,26,23,0);a.r(5,3,22,20,4);a.r(8,6,16,13,5);a.r(4,17,24,9,1);a.r(7,18,18,6,5);a.r(2,15,5,11,6);a.r(25,15,5,11,6);a.r(6,26,3,4,28);a.r(23,26,3,4,28);out(a,'chair')
a=Canvas(24,32);a.poly([(5,22),(19,22),(17,30),(7,30)],5);a.r(6,22,12,2,7)
for x,y in ((4,9),(8,4),(13,2),(18,5),(20,10)):
 a.poly([(12,23),(x-2,y+4),(x,y),(x+2,y+4)],16)
a.r(11,7,2,16,19);out(a,'plant')
a=Canvas(32,32);a.r(0,0,32,32,0);a.r(2,2,28,29,6);a.r(4,4,24,26,2)
for x in (5,17):a.r(x,5,10,24,4);a.r(x+2,7,6,8,2);a.r(x+2,18,6,8,2)
a.r(15,4,2,26,1);a.r(13,16,1,2,29);a.r(18,16,1,2,29);out(a,'door')
a=Canvas(32,32);a.r(0,8,32,24,0);a.r(3,5,26,27,4);a.r(6,2,20,30,4);a.r(8,5,16,27,0);a.r(5,11,22,21,0);out(a,'arch')
# 24x32 characters, independently drawn at native resolution.
def person(red,direction,frame):
 a=Canvas(24,32);hair=18 if red else 2;deep=17 if red else 0;hi=19 if red else 4;breath=1 if red and frame==1 else 0
 for x,step in ((7,frame==1 and not red),(14,frame==2 and not red)):
  a.r(x,25-int(step),4,5,0);a.r(x-1,29,6,2,0);a.r(x,29,4,1,4)
 a.poly([(7,14-breath),(17,14-breath),(20,17-breath),(19,24),(20,27),(4,27),(5,24),(4,17-breath)],0)
 a.poly([(7,16-breath),(17,16-breath),(18,20),(18,24),(19,26),(5,26),(6,24),(6,20)],23 if red else 4)
 a.r(5,18,2,6,3);a.r(17,18,2,6,3);a.r(5,23,2,2,21);a.r(17,23,2,2,21)
 a.poly([(7,3),(10,1),(15,1),(19,4),(20,8),(19,17),(17,20),(6,20),(4,15),(4,8)],deep)
 a.poly([(7,4),(10,2),(15,2),(18,5),(19,9),(18,15),(16,18),(7,18),(5,14),(5,8)],hair)
 if red:a.r(4,11,3,10,deep);a.r(17,10,3,11,deep);a.r(5,13,1,7,hi);a.r(18,13,1,7,hi)
 if direction==1:
  a.r(7,7,10,9,hair);a.r(8,7,8,2,hi)
 else:
  a.r(7,7,10,9,21);a.r(8,15,8,2,20);a.poly([(6,7),(8,4),(15,4),(18,7),(17,9),(14,8),(12,10),(8,9),(6,10)],hair);a.r(8,5,6,1,hi)
  blink=red and frame==2
  a.r(8,11,2,1 if blink else 2,0);a.r(14,11,2,1 if blink else 2,0)
  if direction==2:a.r(14,11,2,2,21)
  if direction==3:a.r(8,11,2,2,21)
  a.r(11,15,2,1,28)
 a.r(8,17-breath,2,2,26);a.r(14,17-breath,2,2,26);a.r(11,20-breath,2,2,8)
 return a
idle=Canvas(96,32)
for f in range(4):
 a=person(True,0,f)
 for y in range(32):idle.p[y*96+f*24:y*96+(f+1)*24]=a.p[y*24:(y+1)*24]
n.png(R/'characters/redhead_480_idle.png',96,32,idle.p)
walk=Canvas(72,128)
for d in range(4):
 for f in range(3):
  a=person(False,d,f)
  for y in range(32):walk.p[(d*32+y)*72+f*24:(d*32+y)*72+(f+1)*24]=a.p[y*24:(y+1)*24]
n.png(R/'characters/max_480_walk.png',72,128,walk.p)
# Tiled maps; no art or maps are overwritten by this generator.
def prop(k,v):return dict(name=k,type='bool' if isinstance(v,bool) else 'float' if isinstance(v,float) else 'int' if isinstance(v,int) else 'string',value=v)
def obj(i,name,x,y,w=0,h=0,typ='',**kw):return dict(id=i,name=name,type=typ,x=x,y=y,width=w,height=h,rotation=0,visible=True,properties=[prop(k,v) for k,v in kw.items()])
def sprite(i,name,x,y,w,h,img):return obj(i,name,x,y,w,h,'sprite',sprite='objects/480_'+img+'.png')
def make(name,W,H):
 layers=[]
 def tl(name,data):layers.append(dict(id=len(layers)+1,name=name,type='tilelayer',width=W,height=H,x=0,y=0,visible=True,opacity=1,data=data))
 def ol(name,objects):layers.append(dict(id=len(layers)+1,name=name,type='objectgroup',x=0,y=0,visible=True,opacity=1,objects=objects,draworder='topdown'))
 floor=[1+(x+y)%2 for y in range(H) for x in range(W)];walls=[0]*(W*H)
 for y in range(H):
  for x in range(W):
   if y<2:walls[y*W+x]=5 if y==0 else 6
   if x==0 or x==W-1 or y==H-1:walls[y*W+x]=7
 x0,x1,y0,y1=(8,19,5,11) if name.endswith('entry') else (5,43,5,7)
 for y in range(y0,y1+1):
  for x in range(x0,x1+1):floor[y*W+x]=17+(0 if y==y0 else 2 if y==y1 else 1)*3+(0 if x==x0 else 2 if x==x1 else 1)
 tl('floor',floor);tl('walls',walls);tl('props_back',[0]*(W*H))
 if name.endswith('entry'):
  visuals=[sprite(100,'coat',33,10,24,40,'coat'),sprite(101,'window',93,1,32,48,'window'),sprite(102,'mirror',165,3,24,32,'mirror'),sprite(103,'console',222,20,48,32,'console'),sprite(104,'dark opening',336,10,32,32,'arch'),sprite(105,'stairs',302,1,32,64,'stairs'),sprite(106,'chair',38,155,32,32,'chair'),sprite(107,'plant',365,155,24,32,'plant'),sprite(108,'front door',208,199,32,32,'door')]
  collision=[obj(210,'coat base',40,44,12,5),obj(211,'console base',228,46,36,5),obj(212,'stairs base',304,59,28,5),obj(213,'chair base',42,180,24,7),obj(214,'plant base',371,182,12,5)]
  ents=[obj(300,'corridor door',W*16-32,75,16,32,'door',target_room='mansion_480_corridor',target_spawn='from_entry',interaction_distance=24),obj(301,'mirror',165,30,24,8,'inspect',message='A dim reflection.' ,interaction_distance=24),obj(302,'key',241,25,14,10,'pickup',message='You found a key.',interaction_distance=24,depth_offset=30),obj(303,'candle',228,24,10,8,'inspect',message='The candle flickers.',interaction_distance=24),obj(305,'redhead',126,97,24,32,'character',sprite='characters/redhead_480_idle.png',frame_width=24,frame_height=32,frames=4,fps=2.0,interaction_distance=24,message='...')]
  spawns=[obj(400,'start',224,188),obj(401,'from_corridor',W*16-65,100)]
  lights=[obj(500,'window',109,48,color='#9fb7c9',radius=58,intensity=0.4,enabled=True,window_beam=True),obj(501,'candle',234,27,color='#e0a457',radius=55,intensity=0.6,enabled=True)]
 else:
  visuals=[sprite(100,'chair',120,35,32,32,'chair'),sprite(101,'plant',450,42,24,32,'plant')]
  collision=[obj(210,'chair base',124,60,24,7),obj(211,'plant base',456,68,12,5)]
  ents=[obj(300,'entry door',16,75,16,32,'door',target_room='mansion_480_entry',target_spawn='from_corridor',interaction_distance=24)]
  spawns=[obj(400,'from_entry',64,100),obj(401,'start',64,100)];lights=[]
 ol('props_depth',visuals);tl('props_front',[0]*(W*H));tl('overhead',[0]*(W*H))
 bounds=[obj(200,'north',0,0,W*16,32),obj(201,'south',0,(H-1)*16,W*16,16),obj(202,'left',0,0,16,H*16),obj(203,'right',(W-1)*16,0,16,H*16)]
 ol('collision',bounds+collision);ol('entities',ents);ol('triggers',[]);ol('spawns',spawns);ol('lights',lights)
 m=dict(type='map',version='1.10',tiledversion='1.10.2',orientation='orthogonal',renderorder='right-down',width=W,height=H,tilewidth=16,tileheight=16,infinite=False,nextlayerid=len(layers)+1,nextobjectid=600,layers=layers,tilesets=[dict(firstgid=1,source='../tilesets/mansion_480.tsj')])
 n.save(R/'rooms'/(name+'.tmj'),(json.dumps(m,ensure_ascii=False,indent=2)+'\n').encode())
make('mansion_480_entry',28,15);make('mansion_480_corridor',48,12)
print('480x270 study assets created; existing files retained.')
