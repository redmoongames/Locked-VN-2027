#!/usr/bin/env python3
"""Create the standalone 320x180 v3 study, in a single native pixel grid."""
import importlib.util,json,sys
from pathlib import Path
args=sys.argv[:];force='--force' in args;sys.argv=[sys.argv[0]]
spec=importlib.util.spec_from_file_location('art',Path(__file__).with_name('generate_480_art.py'));a=importlib.util.module_from_spec(spec);spec.loader.exec_module(a);sys.argv=args
n=a.n;n.FORCE=force;R=n.R;Canvas=a.Canvas;T=n.T
# Lighter accent ramps for a 16-bit, cool-night palette; native opaque pixels only.
extra=['0a0d20','15162d','212744','2c365b','3c4d76','596b91','8ba2be','c2ced4','303148','45445f','635a70','827587','a79ca5','ccd2c8','28434d','33675f','4d927e','8fc4a2','704246','a25a4b','d78860','f2ba7e','ffe0a8','b9563b','db7950','f2a66c','b17a4f','e0a555','ffe288','21516a','3586a1','7cc6cf']
base=len(n.C)
for code in extra:n.C.append(tuple(bytes.fromhex(code))+(255,))
(I0,I1,I2,I3,I4,I5,I6,I7,V0,V1,V2,V3,V4,V5,G0,G1,G2,G3,S0,S1,S2,S3,S4,H0,H1,H2,B0,B1,B2,C0,C1,C2)=range(base,base+len(extra))
gpl='GIMP Palette\nName: Mansion V3 Night\nColumns: 8\n#\n'+''.join('%d %d %d\t%d\n'%(*c[:3],i) for i,c in enumerate(n.C))
n.save(R/'palettes/mansion_v3.gpl',gpl.encode())
# Atlas with 16x16 modular wall directions and small floor tiles.
p=[T]*(128*128)
def r(i,x,y,w,h,col):n.rect(p,128,(i%8)*16+x,(i//8)*16+y,w,h,col)
def fill(i,c):r(i,0,0,16,16,c)
for i in (0,1):
 fill(i,I3)
 for y in (0,8):r(i,0,y,16,1,I2);r(i,0,y+1,16,1,I3);r(i,0 if (i+y//8)%2 else 8,y+1,1,7,I2)
# north wall cap + face
fill(2,I1);r(2,0,1,16,2,V1);r(2,0,3,16,1,I0);r(2,0,6,16,2,I4);r(2,0,12,16,2,I0);r(2,0,14,16,2,V2)
fill(3,I3);r(3,0,0,16,2,V1)
for y in (3,10):r(3,0,y,16,1,I1);r(3,0 if y==3 else 8,y+1,1,6,I1);r(3,2,y+2,4,1,I4)
r(3,0,14,16,2,I1)
# left/right/bottom edges with corners; narrow vertical stripes.
for i in (4,5):
 fill(i,I1);r(i,2 if i==4 else 12,0,2,16,V2);r(i,5 if i==4 else 9,0,2,16,I0);r(i,12 if i==4 else 2,0,2,16,I5)
fill(6,I1);r(6,0,0,16,2,I5);r(6,0,2,16,2,I0);r(6,0,12,16,2,V1)
for i in (7,8):
 fill(i,I1);r(i,0,1,16,2,V1);r(i,0,6,16,2,I4);r(i,1 if i==7 else 13,0,2,16,V2);r(i,12 if i==7 else 2,9,2,7,I5)
for i in (9,10):
 fill(i,I1);r(i,0,0,16,2,I5);r(i,1 if i==9 else 13,0,2,16,V2);r(i,0,12,16,2,V1)
# gallery/checker/stone
fill(11,I2)
for y in (0,8):r(11,0,y,16,1,I1);r(11,8 if y else 0,y+1,1,7,I1)
fill(12,I4);fill(13,I2)
# nine-slice woven blue/violet rug
for i in range(16,25):
 k=i-16;row=k//3;col=k%3;fill(i,I3)
 for y in (4,11):
  for x in (4,11):r(i,x,y,1,1,I4)
 if row==0:r(i,0,0,16,2,C1);r(i,0,3,16,1,B1)
 if row==2:r(i,0,14,16,2,C1);r(i,0,12,16,1,B1)
 if col==0:r(i,0,0,2,16,C1);r(i,3,0,1,16,B1)
 if col==2:r(i,14,0,2,16,C1);r(i,12,0,1,16,B1)
# subtle warm purple rug nine-slice
for i in range(32,41):
 k=i-32;row=k//3;col=k%3;fill(i,V1)
 if row==0:r(i,0,0,16,2,V3);r(i,0,3,16,1,B1)
 if row==2:r(i,0,14,16,2,V3);r(i,0,12,16,1,B1)
 if col==0:r(i,0,0,2,16,V3)
 if col==2:r(i,14,0,2,16,V3)
n.png(R/'tilesets/mansion_v3.png',128,128,p)
n.save(R/'tilesets/mansion_v3.tsj',(json.dumps(dict(type='tileset',version='1.10',name='mansion_v3',tilewidth=16,tileheight=16,tilecount=64,columns=8,image='mansion_v3.png',imagewidth=128,imageheight=128,margin=0,spacing=0),indent=2)+'\n').encode())
def out(c,name):n.png(R/'objects'/('mansion_v3_'+name+'.png'),c.w,c.h,c.p)
# Bright accents in deliberately chunky 1px clusters, matching the source's small sprites.
c=Canvas(16,24);c.r(0,1,16,22,I0);c.r(1,2,14,19,V2);c.r(3,4,10,15,I1);c.r(4,5,8,13,C1);c.r(5,6,6,11,C2);c.r(7,5,2,13,I1);c.r(4,11,8,2,I1);c.r(0,20,16,2,V3);c.r(1,22,14,1,I0);out(c,'window')
c=Canvas(24,32);c.r(0,1,24,30,I0);c.r(1,2,22,27,V2);c.r(2,3,20,25,I3);c.r(3,5,18,5,I0);c.r(3,13,18,5,I0);c.r(3,21,18,5,I0)
for yy in (5,13,21):
 for x,col in ((4,C1),(7,H1),(10,B1),(13,G2),(17,V4)):c.r(x,yy,2,4,col)
c.r(1,29,22,2,V1);c.r(2,31,4,1,I0);c.r(18,31,4,1,I0);out(c,'bookcase')
c=Canvas(64,24);c.r(0,4,64,17,I0);c.r(1,3,62,4,V3);c.r(2,4,60,1,V4);c.r(2,8,60,10,I4)
for x in (4,19,34,49):c.r(x,9,12,8,I2);c.r(x+1,10,10,5,I3);c.r(x+5,11,2,1,B1)
c.r(1,18,62,3,V1)
for x in (3,18,33,48,58):c.r(x,21,3,2,I0)
out(c,'counter')
c=Canvas(16,16);c.r(2,1,12,13,I0);c.r(3,2,10,5,B1);c.r(4,3,8,3,B2);c.r(3,7,10,5,I3);c.r(2,12,2,4,V1);c.r(12,12,2,4,V1);out(c,'chair')
c=Canvas(40,24);c.r(0,4,40,15,I0);c.r(1,3,38,5,V3);c.r(2,4,36,2,V4);c.r(2,9,36,7,V1)
for x in (3,34):c.r(x,16,3,7,I0);c.r(x+1,16,1,6,V3)
c.r(7,5,8,3,C2);c.r(9,4,4,1,V5);c.r(26,3,3,4,B1);c.r(27,1,1,2,B2);out(c,'table')
c=Canvas(16,24);c.poly([(4,16),(12,16),(11,22),(5,22)],V2);c.r(4,16,8,2,V4)
for x,y in ((2,7),(4,3),(8,1),(12,4),(14,8)):
 c.poly([(8,17),(x-1,y+3),(x,y),(x+2,y+3)],G1);c.r(x,y+1,1,2,G3)
c.r(7,7,2,9,G2);out(c,'plant')
c=Canvas(32,24);c.poly([(2,5),(5,2),(27,2),(30,5),(30,20),(2,20)],I0);c.r(4,4,24,10,V2);c.r(5,4,22,2,V3);c.r(7,7,18,6,V1);c.r(4,14,24,5,V3);c.r(6,14,20,1,V4)
for x in (0,27):c.r(x,12,5,8,I0);c.r(x+1,12,4,6,V2)
c.r(4,20,4,2,B0);c.r(24,20,4,2,B0);out(c,'sofa')
c=Canvas(24,32);c.r(7,0,10,12,I1);c.r(8,0,8,12,I4);c.r(2,11,20,19,I0);c.r(3,12,18,15,V2);c.r(5,15,14,12,I1);c.poly([(8,25),(7,20),(10,22),(12,17),(15,23),(17,21),(18,26),(16,28),(9,28)],B1);c.r(10,25,5,3,B2);c.r(1,29,22,2,I4);out(c,'fireplace')
c=Canvas(32,32);c.r(0,0,32,32,I0);c.r(3,0,26,30,I2)
for y in range(1,30,5):c.r(3,y,26,2,I5);c.r(3,y+2,26,1,I1)
c.r(0,0,3,30,V2);c.r(29,0,3,30,V2);c.r(0,29,32,3,I0);out(c,'stairs')
c=Canvas(12,16);c.r(2,1,8,4,V3);c.r(1,5,10,8,V2);c.r(2,13,8,2,I1);c.r(3,7,2,4,V4);out(c,'vase')
# 16x24 pixel characters with different front/back/profile heads.
def person(red,direction,frame):
 c=Canvas(16,24);hair=H1 if red else I2;dark=H0 if red else I0;highlight=H2 if red else I4;bob=1 if red and frame==1 else 0
 for x,step in ((4,frame==1 and not red),(9,frame==2 and not red)):
  c.r(x,19-int(step),3,4,I0);c.r(x-1,22,5,2,I0);c.r(x,22,3,1,V2)
 c.poly([(4,11-bob),(11,11-bob),(13,13-bob),(13,18),(14,20),(2,20),(3,18),(2,13-bob)],I0);c.r(4,13-bob,8,6,I4);c.r(3,15-bob,2,4,I5);c.r(11,15-bob,2,4,I5);c.r(3,18-bob,2,1,S2);c.r(11,18-bob,2,1,S2)
 if red:c.r(3,19,10,1,C1);c.r(4,20,8,1,V5)
 else:c.r(7,14,2,5,I1);c.r(5,14,1,3,I6);c.r(10,16,1,1,B1)
 c.poly([(4,3),(6,1),(10,1),(12,3),(13,7),(12,12),(10,14),(4,13),(2,10),(2,6)],dark);c.r(4,3,8,8,hair);c.r(5,2,6,2,highlight)
 if red:c.r(2,8,3,8,dark);c.r(11,8,3,8,dark);c.r(3,9,1,5,highlight);c.r(12,9,1,5,hair)
 if direction==1:c.r(4,5,8,7,hair);c.r(5,4,5,1,highlight)
 else:
  c.r(4,6,8,6,S2);c.r(5,11,6,1,S1);c.poly([(3,6),(4,4),(6,3),(10,3),(12,5),(12,7),(9,6),(7,8),(5,7),(3,8)],hair);c.r(5,4,4,1,highlight)
  blink=red and frame==2;c.r(5,8,2,1 if blink else 2,I0);c.r(9,8,2,1 if blink else 2,I0)
  if direction==2:c.r(9,8,2,2,S2)
  if direction==3:c.r(5,8,2,2,S2)
 c.r(5,12-bob,2,2,V5);c.r(9,12-bob,2,2,V5);c.r(7,14-bob,2,1,C2)
 return c
idle=Canvas(64,24)
for f in range(4):
 c=person(True,0,f)
 for y in range(24):idle.p[y*64+f*16:y*64+(f+1)*16]=c.p[y*16:(y+1)*16]
n.png(R/'characters/redhead_v3_idle.png',64,24,idle.p)
walk=Canvas(48,96)
for d in range(4):
 for f in range(3):
  c=person(False,d,f)
  for y in range(24):walk.p[(d*24+y)*48+f*16:(d*24+y)*48+(f+1)*16]=c.p[y*16:(y+1)*16]
n.png(R/'characters/max_v3_walk.png',48,96,walk.p)
def prop(k,v):return dict(name=k,type='bool' if isinstance(v,bool) else 'float' if isinstance(v,float) else 'int' if isinstance(v,int) else 'string',value=v)
def obj(i,name,x,y,w=0,h=0,typ='',**kw):return dict(id=i,name=name,type=typ,x=x,y=y,width=w,height=h,rotation=0,visible=True,properties=[prop(k,v) for k,v in kw.items()])
def sprite(i,name,x,y,w,h,img):return obj(i,name,x,y,w,h,'sprite',sprite='objects/mansion_v3_'+img+'.png')
W,H=56,18
# Three overlapping regions form one irregular, unbroken level.
def in_room(x,y):
 return (1<=x<=17 and 4<=y<=13) or (8<=x<=13 and 2<=y<=3) or (18<=x<=35 and 6<=y<=12) or (36<=x<=54 and 4<=y<=14) or (43<=x<=49 and 2<=y<=3)
mask=[[in_room(x,y) for x in range(W)] for y in range(H)]
def inside(x,y):return 0<=x<W and 0<=y<H and mask[y][x]
floor=[0]*(W*H);walls=[0]*(W*H);solid=[[not mask[y][x] for x in range(W)] for y in range(H)]
for y in range(H):
 for x in range(W):
  if not inside(x,y):continue
  floor[y*W+x]=1+((x//2+y)%2) if x<=17 else 12 if x<=35 else 1+((x+y//2)%2)
  top=not inside(x,y-1);bottom=not inside(x,y+1);left=not inside(x-1,y);right=not inside(x+1,y)
  if top or bottom or left or right:
   k=(7 if top and left else 8 if top and right else 9 if bottom and left else 10 if bottom and right else 2 if top else 6 if bottom else 4 if left else 5)
   walls[y*W+x]=k+1;solid[y][x]=True
# Inside face immediately below each north-facing cap.
for y in range(1,H):
 for x in range(W):
  if inside(x,y) and not solid[y][x] and walls[(y-1)*W+x] in (3,8,9):walls[y*W+x]=4;solid[y][x]=True
# Adjoining walls have three-tile-wide openings; the two sides touch across the opening.
for x in (17,18,35,36):
 for y in range(H):
  if inside(x,y) and not 8<=y<=10:
   walls[y*W+x]=5 if x in (18,36) else 6;solid[y][x]=True
# Decorate open floor with area rugs.
def carpet(x0,y0,x1,y1,basegid):
 for yy in range(y0,y1+1):
  for xx in range(x0,x1+1):
   if inside(xx,yy) and not solid[yy][xx]:
    row=0 if yy==y0 else 2 if yy==y1 else 1;col=0 if xx==x0 else 2 if xx==x1 else 1;floor[yy*W+xx]=basegid+row*3+col
carpet(3,7,9,11,17);carpet(19,8,34,10,17);carpet(41,8,48,11,33)
layers=[]
def tl(name,data):layers.append(dict(id=len(layers)+1,name=name,type='tilelayer',width=W,height=H,x=0,y=0,visible=True,opacity=1,data=data))
def ol(name,objs):layers.append(dict(id=len(layers)+1,name=name,type='objectgroup',x=0,y=0,visible=True,opacity=1,objects=objs,draworder='topdown'))
tl('floor',floor);tl('walls',walls);tl('props_back',[0]*(W*H))
visuals=[sprite(100,'entry window',38,64,16,24,'window'),sprite(101,'entry bookcase',74,68,24,32,'bookcase'),sprite(102,'entry stairs',190,48,32,32,'stairs'),sprite(103,'entry counter',190,80,64,24,'counter'),sprite(104,'entry vase',252,88,12,16,'vase'),sprite(105,'entry table',55,172,40,24,'table'),sprite(106,'entry chair',38,180,16,16,'chair'),sprite(107,'entry plant',110,172,16,24,'plant'),sprite(108,'hall window one',330,96,16,24,'window'),sprite(109,'hall window two',410,96,16,24,'window'),sprite(110,'hall bookcase',505,96,24,32,'bookcase'),sprite(111,'hall sofa',430,166,32,24,'sofa'),sprite(112,'hall plant',485,166,16,24,'plant'),sprite(113,'study window',605,64,16,24,'window'),sprite(114,'study fireplace',700,64,24,32,'fireplace'),sprite(115,'study bookcase',780,64,24,32,'bookcase'),sprite(116,'study table',700,168,40,24,'table'),sprite(117,'study chair',678,176,16,16,'chair'),sprite(118,'study sofa',770,168,32,24,'sofa'),sprite(119,'study plant',820,168,16,24,'plant')]
ol('props_depth',visuals);tl('props_front',[0]*(W*H));tl('overhead',[0]*(W*H))
# Merge solid cells into one horizontal rectangle per run.
col=[];counter=200
for y in range(H):
 x=0
 while x<W:
  if not solid[y][x]:x+=1;continue
  start=x
  while x<W and solid[y][x]:x+=1
  col.append(obj(counter,'wall',start*16,y*16,(x-start)*16,16));counter+=1
for name,x,y,w,h in [('bookcase base',76,94,20,6),('stairs base',192,76,28,4),('counter base',192,99,60,5),('vase base',254,100,8,4),('table base',57,190,36,6),('chair base',40,192,12,4),('plant base',113,192,10,4),('hall bookcase base',507,122,20,6),('hall sofa base',432,186,28,4),('hall plant base',488,186,10,4),('fireplace base',702,90,20,6),('study bookcase base',782,90,20,6),('study table base',702,186,36,6),('study chair base',680,188,12,4),('study sofa base',772,188,28,4),('study plant base',823,188,10,4)]:
 col.append(obj(counter,name,x,y,w,h));counter+=1
ol('collision',col)
entities=[obj(500,'redhead',116,128,16,24,'character',sprite='characters/redhead_v3_idle.png',frame_width=16,frame_height=24,frames=4,fps=2.0,foot_width=10,foot_height=5,interaction_distance=22,message='...'),obj(501,'fireplace',700,70,24,20,'inspect',interaction_distance=28,message='The fire is still warm.'),obj(502,'bookcase',74,75,24,20,'inspect',interaction_distance=24,message='Dusty books.')]
ol('entities',entities);ol('triggers',[]);ol('spawns',[obj(600,'start',80,134),obj(601,'view_hall',400,150),obj(602,'view_study',720,150)])
lights=[obj(700,'entry window',46,90,color='#9fb7c9',radius=40,intensity=0.35,enabled=True,window_beam=True),obj(701,'hall window',338,122,color='#9fb7c9',radius=40,intensity=0.3,enabled=True),obj(702,'fire',712,88,color='#e0a457',radius=45,intensity=0.7,enabled=True)]
ol('lights',lights)
m=dict(type='map',version='1.10',tiledversion='1.10.2',orientation='orthogonal',renderorder='right-down',width=W,height=H,tilewidth=16,tileheight=16,infinite=False,nextlayerid=len(layers)+1,nextobjectid=800,layers=layers,tilesets=[dict(firstgid=1,source='../tilesets/mansion_v3.tsj')],properties=[prop('player_sprite','characters/max_v3_walk.png'),prop('player_frame_width',16),prop('player_frame_height',24),prop('player_foot_width',10),prop('player_foot_height',5)])
n.save(R/'rooms/mansion_v3_world.tmj',(json.dumps(m,ensure_ascii=False,indent=2)+'\n').encode())
print('v3 sprites and seamless world generated; existing files kept unless --force.')
