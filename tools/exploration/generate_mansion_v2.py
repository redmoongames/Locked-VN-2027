#!/usr/bin/env python3
"""Create a separate, connected mansion study; does not alter the original rooms."""
import importlib.util, json, sys
from pathlib import Path
# Import drawing helpers without enabling their optional overwrite flag.
args=sys.argv[:];sys.argv=[sys.argv[0]]
spec=importlib.util.spec_from_file_location('art',Path(__file__).with_name('generate_480_art.py'));art=importlib.util.module_from_spec(spec);spec.loader.exec_module(art);sys.argv=args
n=art.n;n.FORCE=False;R=n.R;Canvas=art.Canvas;T=n.T
DARK,INK,WALL,WALL2,MOULD,BLUE1,BLUE2,ICE=art.DARK,art.INK,art.WALL,art.WALL2,art.MOULD,art.BLUE1,art.BLUE2,art.ICE
WOOD0,WOOD1,WOOD2,WOOD3,WOOD4,CREAM=art.WOOD0,art.WOOD1,art.WOOD2,art.WOOD3,art.WOOD4,art.CREAM
LEAF0,LEAF1,LEAF2,LEAF3=art.LEAF0,art.LEAF1,art.LEAF2,art.LEAF3
# 16px tiles. Each tile and prop is drawn in the same native pixel grid.
p=[T]*(128*128)
def rect(i,x,y,w,h,col):n.rect(p,128,(i%8)*16+x,(i//8)*16+y,w,h,col)
def tile(i,col):rect(i,0,0,16,16,col)
# Wood boards.
for i in (0,1):
 tile(i,WOOD0 if i==0 else WOOD1)
 for y in (0,8):
  rect(i,0,y,16,1,INK);rect(i,0,y+1,16,1,WOOD2)
  rect(i,0 if (i+y//8)%2==0 else 8,y+1,1,7,INK)
# Cool stone, dark/light checkerboard.
tile(2,4)
for y in (0,8):rect(2,0,y,16,1,2);rect(2,8 if y else 0,y+1,1,7,2)
tile(3,2);tile(4,BLUE1)
# Architectural top, wallpaper, wooden dado, stone face and stone base.
tile(5,INK);rect(5,0,1,16,2,MOULD);rect(5,0,4,16,2,DARK);rect(5,0,12,16,2,WOOD1)
tile(6,WALL)
for x,y in ((3,3),(11,3),(7,10)):
 rect(6,x,y,1,1,MOULD);rect(6,x-1,y+1,3,1,WALL2);rect(6,x,y+2,1,1,WALL2)
tile(7,WOOD0);rect(7,0,0,16,2,WOOD3);rect(7,0,14,16,2,INK);rect(7,2,4,12,8,WOOD2);rect(7,3,5,10,6,WOOD1)
tile(8,4)
for y in (0,8):
 rect(8,0,y,16,1,2);rect(8,0 if y==0 else 8,y+1,1,7,2);rect(8,2,y+2,4,1,5)
tile(9,2);rect(9,0,0,16,3,BLUE1);rect(9,0,3,16,2,INK);rect(9,1,7,14,6,4);rect(9,0,14,16,2,INK)
# Vertical sides of corridors, 16px columns.
for i in (10,11):
 tile(i,INK);rect(i,2 if i==10 else 12,0,2,16,BLUE1);rect(i,5 if i==10 else 9,0,3,16,4);rect(i,8 if i==10 else 5,0,1,16,MOULD)
# Nine-slice rug with a decorative border. GIDs 17..25.
for i in range(16,25):
 k=i-16;row=k//3;col=k%3;tile(i,WALL)
 for y in range(2,16,5):
  for x in range((y//5%2)*3+2,16,7):rect(i,x,y,1,1,WALL2)
 if row==0:rect(i,0,0,16,2,WOOD3);rect(i,0,3,16,1,MOULD);rect(i,0,6,16,1,BLUE1)
 if row==2:rect(i,0,14,16,2,WOOD3);rect(i,0,12,16,1,MOULD);rect(i,0,9,16,1,BLUE1)
 if col==0:rect(i,0,0,2,16,WOOD3);rect(i,3,0,1,16,MOULD);rect(i,6,0,1,16,BLUE1)
 if col==2:rect(i,14,0,2,16,WOOD3);rect(i,12,0,1,16,MOULD);rect(i,9,0,1,16,BLUE1)
# Bottom edge and corners.
tile(25,INK);rect(25,0,0,16,2,BLUE1);rect(25,0,3,16,2,DARK);rect(25,0,13,16,2,MOULD)
tile(26,INK);rect(26,0,0,16,2,BLUE1);rect(26,2,0,2,16,BLUE1);rect(26,4,0,2,16,DARK)
tile(27,INK);rect(27,0,0,16,2,BLUE1);rect(27,12,0,2,16,BLUE1);rect(27,10,0,2,16,DARK)
n.png(R/'tilesets/mansion_v2_base.png',128,128,p)
n.save(R/'tilesets/mansion_v2_base.tsj',(json.dumps(dict(type='tileset',version='1.10',name='mansion_v2_base',tilewidth=16,tileheight=16,tilecount=64,columns=8,image='mansion_v2_base.png',imagewidth=128,imageheight=128,margin=0,spacing=0),indent=2)+'\n').encode())
def out(a,name):n.png(R/'objects'/('mansion_v2_'+name+'.png'),a.w,a.h,a.p)
# Tall arched window: 32x48, exactly 3 wall tiles high.
a=Canvas(32,48);a.r(0,10,32,38,INK);a.r(2,6,28,42,BLUE1);a.r(5,3,22,45,BLUE2);a.r(8,1,16,47,BLUE1);a.r(7,8,18,36,INK);a.r(9,8,14,34,4);a.oval(20,15,3,3,ICE);a.r(15,8,2,34,INK);a.r(9,21,14,2,INK);a.r(9,32,14,2,INK);a.r(3,43,26,3,BLUE2);a.r(1,46,30,2,INK);out(a,'window')
# Curtains are part of the sprite, rather than a layer of baked lighting.
a=Canvas(40,48);a.r(3,2,34,44,INK);a.r(6,4,28,39,BLUE1);a.r(9,6,22,35,4);a.r(19,6,2,35,INK);a.r(9,19,22,2,INK);a.r(9,30,22,2,INK);a.oval(25,12,3,3,ICE)
a.poly([(0,0),(9,0),(9,20),(7,30),(3,43),(0,46)],WOOD0);a.poly([(2,2),(6,2),(7,19),(5,30),(2,39)],WOOD2);a.poly([(40,0),(31,0),(31,20),(33,30),(37,43),(40,46)],WOOD0);a.poly([(38,2),(34,2),(33,19),(35,30),(38,39)],WOOD2);a.r(0,0,40,2,WOOD3);a.r(1,29,7,2,29);a.r(32,29,7,2,29);a.r(4,44,32,3,MOULD);out(a,'curtain_window')
# 64x80 grand staircase, half the screen height in this native scale.
a=Canvas(64,80);a.r(0,0,64,80,INK);a.r(4,0,56,76,2);a.r(12,0,40,72,WALL);a.r(16,0,32,70,WOOD0)
for y in range(3,70,6):a.r(10,y,44,2,BLUE1);a.r(17,y+2,30,1,WOOD3)
for x in (2,56):
 a.r(x,0,6,74,BLUE1);a.r(x+1,0,2,72,BLUE2);a.oval(x+3,6,4,4,MOULD);a.oval(x+3,67,4,4,MOULD)
a.r(4,74,56,4,INK);a.r(9,76,46,2,BLUE1);out(a,'stairs')
# Deep arch; separate sprite with a physical base assigned in map.
a=Canvas(48,56);a.r(1,14,46,42,INK);a.r(4,9,40,47,4);a.r(8,5,32,51,BLUE1);a.r(12,2,24,54,BLUE2);a.r(12,9,24,47,INK);a.r(7,15,34,41,INK);a.r(5,52,38,4,BLUE1);out(a,'arch')
# Upright piano and bench.
a=Canvas(64,48);a.r(2,8,60,32,INK);a.r(5,5,54,31,WOOD1);a.r(8,8,48,14,WOOD2);a.r(8,23,48,8,DARK);a.r(10,24,44,5,CREAM)
for x in range(11,53,4):a.r(x,24,2,3,INK)
for x in (5,54):a.r(x,37,5,8,WOOD0);a.r(x+1,39,3,6,WOOD2)
a.r(1,5,62,3,WOOD3);a.r(4,5,56,1,WOOD4);out(a,'piano')
a=Canvas(32,16);a.r(1,2,30,4,INK);a.r(3,2,26,3,WOOD3);a.r(4,6,24,4,WOOD1);a.r(5,10,3,5,WOOD0);a.r(24,10,3,5,WOOD0);out(a,'bench')
# Stone column/pillar.
a=Canvas(24,64);a.r(0,4,24,6,INK);a.r(2,2,20,6,BLUE1);a.r(4,8,16,47,4);a.r(6,9,3,44,BLUE1);a.r(17,9,2,44,2);a.r(2,54,20,5,BLUE1);a.r(0,59,24,4,INK);a.r(2,59,20,2,BLUE2);out(a,'column')
# Kitchen counter with wood top, stove opening and cupboards.
a=Canvas(64,40);a.r(0,4,64,33,INK);a.r(2,3,60,4,WOOD3);a.r(4,2,56,1,WOOD4);a.r(3,8,58,26,WOOD1)
for x in (5,24,43):a.r(x,10,16,20,WOOD2);a.r(x+2,12,12,16,WOOD0);a.r(x+12,19,1,2,29)
a.r(3,34,58,3,INK);a.r(4,37,4,2,WOOD2);a.r(56,37,4,2,WOOD2);out(a,'counter')
# Table with dishes in native pixels, no transparency effects.
a=Canvas(48,32);a.r(0,6,48,5,INK);a.r(3,3,42,5,WOOD2);a.r(4,3,40,1,WOOD4);a.r(4,11,40,8,WOOD1);a.r(6,19,4,11,INK);a.r(38,19,4,11,INK);a.r(7,20,2,9,WOOD3);a.r(39,20,2,9,WOOD3);a.oval(18,6,6,2,BLUE2);a.oval(18,6,4,1,CREAM);out(a,'table')
# Kitchen oven: distinct iron surround and warm fire pixels.
a=Canvas(32,48);a.r(2,2,28,44,INK);a.r(4,3,24,40,4);a.r(6,5,20,7,BLUE1);a.r(6,14,20,25,INK);a.r(8,16,16,21,WOOD0);a.poly([(11,32),(10,25),(13,28),(15,20),(18,28),(20,24),(22,32),(20,35),(12,35)],29);a.poly([(14,33),(14,29),(16,25),(18,30),(19,33)],30);a.r(3,41,26,4,BLUE1);out(a,'oven')
# Objects in the map use these as a single world with three continuous areas.
def prop(k,v):return dict(name=k,type='bool' if isinstance(v,bool) else 'float' if isinstance(v,float) else 'int' if isinstance(v,int) else 'string',value=v)
def obj(i,name,x,y,w=0,h=0,typ='',**kw):return dict(id=i,name=name,type=typ,x=x,y=y,width=w,height=h,rotation=0,visible=True,properties=[prop(k,v) for k,v in kw.items()])
def sprite(i,name,x,y,w,h,img):return obj(i,name,x,y,w,h,'sprite',sprite='objects/mansion_v2_'+img+'.png')
W,H=76,20;layers=[]
def tl(name,data):layers.append(dict(id=len(layers)+1,name=name,type='tilelayer',width=W,height=H,x=0,y=0,visible=True,opacity=1,data=data))
def ol(name,objects):layers.append(dict(id=len(layers)+1,name=name,type='objectgroup',x=0,y=0,visible=True,opacity=1,objects=objects,draworder='topdown'))
floor=[]
for y in range(H):
 for x in range(W):
  # Entry chequerboard, central wood, kitchen stone.
  gid=(4+(x+y)%2) if x<28 else (1+(x+y)%2) if x<48 else 3
  floor.append(gid)
# A broad entry carpet and continuous runner in the hall.
def carpet(x0,y0,x1,y1):
 for y in range(y0,y1+1):
  for x in range(x0,x1+1):
   row=0 if y==y0 else 2 if y==y1 else 1;col=0 if x==x0 else 2 if x==x1 else 1;floor[y*W+x]=17+row*3+col
carpet(6,8,23,14);carpet(29,9,47,13)
walls=[0]*(W*H)
for y in range(H):
 for x in range(W):
  if y==0:walls[y*W+x]=6
  elif y==1:walls[y*W+x]=9 if x<28 or x>=48 else 7
  elif y==2:walls[y*W+x]=10 if x<28 or x>=48 else 8
  if x==0 and y>2:walls[y*W+x]=11
  if x==W-1 and y>2:walls[y*W+x]=12
  if y==H-1:walls[y*W+x]=27 if x==0 else 28 if x==W-1 else 26
  # Structural dividers, with six-tile clear passages.
  if x in (28,48) and 3<=y<H-1 and not 8<=y<=13:walls[y*W+x]=11 if x==28 else 12
# Core layers in contract order.
tl('floor',floor);tl('walls',walls);tl('props_back',[0]*(W*H))
visuals=[sprite(100,'entry window',72,0,32,48,'window'),sprite(101,'entry window two',208,0,32,48,'window'),sprite(102,'grand stairs',345,48,64,80,'stairs'),sprite(103,'entrance piano',42,230,64,48,'piano'),sprite(104,'piano bench',68,277,32,16,'bench'),sprite(105,'hall window one',495,0,40,48,'curtain_window'),sprite(106,'hall window two',610,0,40,48,'curtain_window'),sprite(107,'hall column one',505,65,24,64,'column'),sprite(108,'hall column two',672,65,24,64,'column'),sprite(109,'hall bench',595,242,32,16,'bench'),sprite(110,'kitchen arch',805,0,48,56,'arch'),sprite(111,'kitchen counter',880,48,64,40,'counter'),sprite(112,'kitchen oven',1000,48,32,48,'oven'),sprite(113,'kitchen table',995,230,48,32,'table')]
# Add the preserved, already native pixel furniture sprites in several rooms.
def oldsprite(i,name,x,y,w,h,path):return obj(i,name,x,y,w,h,'sprite',sprite=path)
visuals += [oldsprite(114,'clock',128,0,24,56,'objects/reference480_clock.png'),oldsprite(115,'hall bookcase',705,4,48,48,'objects/reference480_bookcase.png'),oldsprite(116,'kitchen lamp',1090,224,16,48,'objects/reference480_floor_lamp.png')]
ol('props_depth',visuals);tl('props_front',[0]*(W*H));tl('overhead',[0]*(W*H))
# Rectangles at visible bases, plus walls with matching clear openings.
col=[obj(200,'north',0,0,W*16,48),obj(201,'south',0,(H-1)*16,W*16,16),obj(202,'west',0,0,16,H*16),obj(203,'east',(W-1)*16,0,16,H*16)]
for i,x in enumerate((28,48)):
 col += [obj(210+i*2,'divider upper',x*16,48,16,80),obj(211+i*2,'divider lower',x*16,224,16,80)]
for i,(name,x,y,w,h) in enumerate([('stairs base',350,121,55,7),('piano base',46,270,56,8),('bench base',70,286,28,6),('clock base',132,50,16,6),('column base one',507,121,20,8),('column base two',674,121,20,8),('hall bench base',597,251,28,6),('counter base',883,82,58,6),('oven base',1003,89,26,7),('table base',998,254,42,8),('bookcase base',708,45,42,7),('lamp base',1093,266,10,6)]):col.append(obj(230+i,name,x,y,w,h))
ol('collision',col)
entities=[obj(300,'redhead',265,68,24,32,'character',sprite='characters/redhead_480_v2_idle.png',frame_width=24,frame_height=32,frames=4,fps=2.0,interaction_distance=28,message='...'),obj(301,'piano',45,235,54,32,'inspect',interaction_distance=24,message='An old piano.'),obj(302,'kitchen oven',1000,48,32,40,'inspect',interaction_distance=32,message='A warm stove.')]
ol('entities',entities);ol('triggers',[]);ol('spawns',[obj(400,'start',184,112),obj(401,'view_hall',590,112),obj(402,'view_kitchen',1000,112)])
lights=[obj(500,'entry window',88,48,color='#9fb7c9',radius=64,intensity=0.4,enabled=True,window_beam=True),obj(501,'hall window',515,48,color='#9fb7c9',radius=64,intensity=0.4,enabled=True,window_beam=True),obj(502,'oven',1016,80,color='#e0a457',radius=65,intensity=0.8,enabled=True),obj(503,'lamp',1098,228,color='#e0a457',radius=48,intensity=0.4,enabled=True)]
ol('lights',lights)
m=dict(type='map',version='1.10',tiledversion='1.10.2',orientation='orthogonal',renderorder='right-down',width=W,height=H,tilewidth=16,tileheight=16,infinite=False,nextlayerid=len(layers)+1,nextobjectid=600,layers=layers,tilesets=[dict(firstgid=1,source='../tilesets/mansion_v2_base.tsj')])
n.save(R/'rooms/mansion_v2_world.tmj',(json.dumps(m,ensure_ascii=False,indent=2)+'\n').encode())
print('Standalone v2 world and sprites created; existing files were preserved.')
