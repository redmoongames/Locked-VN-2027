#!/usr/bin/env python3
"""Generate first-pass pixel-art sprites; never modifies maps or existing files by default."""
import importlib.util, math, sys, json
from pathlib import Path
here=Path(__file__).resolve().parent
force='--force' in sys.argv
args=sys.argv[:];sys.argv=[sys.argv[0]]
spec=importlib.util.spec_from_file_location('night',here/'generate_night_assets.py');n=importlib.util.module_from_spec(spec);spec.loader.exec_module(n)
sys.argv=args
R=n.R; C=n.C; T=n.T
for color in ('2b3b3a','3f5a52','8a8f7a'):C.append(tuple(bytes.fromhex(color))+(255,))
# This generator creates separate files and never overwrites the night assets.
n.FORCE=force
class Canvas:
 def __init__(self,w,h):self.w=w;self.h=h;self.p=[T]*(w*h)
 def r(self,x,y,w,h,c):n.rect(self.p,self.w,x,y,w,h,c)
 def poly(self,pts,c):
  for y in range(max(0,min(b for a,b in pts)),min(self.h,max(b for a,b in pts)+1)):
   cuts=[]
   for (x1,y1),(x2,y2) in zip(pts,pts[1:]+pts[:1]):
    if (y1<=y<y2) or (y2<=y<y1):cuts.append(x1+(y-y1)*(x2-x1)/(y2-y1))
   cuts.sort()
   for i in range(0,len(cuts)-1,2):self.r(math.ceil(cuts[i]),y,max(1,math.floor(cuts[i+1])-math.ceil(cuts[i])+1),1,c)
 def oval(self,cx,cy,rx,ry,c):
  for y in range(-ry,ry+1):
   width=int(rx*math.sqrt(max(0,1-y*y/(ry*ry)))) if ry else rx
   self.r(cx-width,cy+y,width*2+1,1,c)
 def save(self,name):n.png(R/'objects'/name,self.w,self.h,self.p)
# Wall window, 64 x 80, curtains, mullions and a moon.
a=Canvas(64,80)
a.r(2,2,60,74,0);a.r(5,3,54,71,4);a.r(8,7,48,61,1);a.r(12,9,40,55,5);a.r(14,11,36,51,3)
a.oval(39,20,5,5,8);a.r(13,30,38,2,2);a.r(13,49,38,2,2);a.r(31,10,3,56,2)
for x in (10,48):a.r(x,9,4,58,6)
a.r(4,67,56,5,6);a.r(1,73,62,4,2)
a.poly([(2,4),(16,5),(15,37),(11,52),(8,66),(2,70)],10);a.poly([(4,8),(13,8),(12,37),(8,57),(4,62)],12)
a.poly([(62,4),(48,5),(49,37),(53,52),(56,66),(62,70)],10);a.poly([(60,8),(51,8),(52,37),(56,57),(60,62)],12)
a.r(2,2,60,4,6);a.r(1,1,62,2,2);a.r(3,43,9,3,14);a.r(52,43,9,3,14);a.save('window.png')
# Mirror: stepped oval frame and glints.
a=Canvas(48,64);a.oval(24,30,20,28,0);a.oval(24,30,17,26,28);a.oval(24,30,15,24,29);a.oval(24,30,12,21,2);a.oval(24,30,10,19,6)
for i in range(13):a.r(17+i,38-i,2,2,7)
a.r(19,0,10,3,29);a.r(22,59,5,4,28);a.save('mirror.png')
# Console: table top, drawers, feet and small candle.
a=Canvas(80,64);a.r(4,23,72,5,0);a.r(6,19,68,5,6);a.r(9,17,62,3,7);a.r(7,28,66,19,0);a.r(10,28,60,15,3);a.r(12,30,25,10,4);a.r(43,30,25,10,4);a.r(24,34,3,2,29);a.r(55,34,3,2,29)
for x in (10,64):a.r(x,43,6,15,0);a.r(x+1,44,3,13,5);a.r(x-1,57,8,3,2)
a.r(18,13,10,3,28);a.r(21,7,4,6,27);a.r(22,4,2,3,30);a.save('console.png')
# Coat stand: hooks and a hanging coat.
a=Canvas(48,80);a.r(22,8,5,61,0);a.r(23,7,3,62,28);a.oval(24,7,4,5,29)
a.poly([(22,20),(12,20),(7,16),(6,11),(4,11),(4,17),(10,23),(22,24)],28)
a.poly([(27,20),(37,20),(42,16),(42,11),(44,11),(44,18),(38,23),(27,24)],28)
a.poly([(24,64),(16,65),(9,72),(7,76),(11,77),(18,70),(24,69)],28);a.poly([(26,64),(33,65),(41,73),(41,77),(37,77),(31,70),(25,69)],28)
a.poly([(28,22),(34,22),(39,27),(39,53),(36,57),(29,54),(27,44)],1);a.poly([(29,24),(33,23),(37,29),(37,52),(32,53),(29,47)],5);a.r(32,30,1,2,8);a.r(32,36,1,2,8);a.save('coat_stand.png')
# Staircase: horizontal treads and rails, 64 x 112.
a=Canvas(64,112);a.r(1,0,62,111,0);a.r(6,0,52,108,2);a.r(11,0,42,104,10);a.r(14,0,36,103,12)
for y in range(1,104,11):a.r(14,y,36,2,14);a.r(14,y+3,36,2,10)
for x in (3,56):a.r(x,1,5,103,5);a.r(x+1,1,2,101,7);a.oval(x+2,8,4,5,7);a.oval(x+2,96,4,5,7)
a.r(7,105,50,5,1);a.save('stairs.png')
# Armchair, with upholstery and cloth shading.
a=Canvas(64,64);a.r(9,11,46,39,0);a.r(12,8,40,32,2);a.r(15,10,34,27,5);a.r(18,13,28,21,4)
for x,y in ((22,18),(32,18),(42,18),(27,25),(37,25)):a.r(x,y,2,2,2)
a.r(7,30,9,22,1);a.r(48,30,9,22,1);a.r(9,32,6,16,6);a.r(49,32,6,16,6);a.r(15,34,34,16,0);a.r(17,35,30,12,5);a.r(19,36,26,3,6)
for x in (13,46):a.r(x,50,5,8,0);a.r(x+1,51,3,5,28)
a.save('armchair.png')
# Plant: pot, foliage in discrete leaf clusters.
a=Canvas(48,64);a.oval(24,44,11,4,0);a.poly([(12,44),(36,44),(32,60),(16,60)],0);a.poly([(14,45),(34,45),(30,58),(18,58)],5);a.r(17,48,14,2,7);a.r(18,55,12,1,6)
for dx,dy in [(-13,-13),(-8,-22),(0,-26),(8,-22),(13,-13),(-15,-5),(15,-5)]:
 x=24+dx;y=40+dy;a.poly([(24,43),(x-3,y+6),(x-2,y+1),(x+1,y),(x+4,y+4),(24,43)],31);a.poly([(24,40),(x-1,y+5),(x+1,y+2),(x+2,y+6)],32)
a.r(23,19,2,25,32);a.save('plant.png')
# Dark arch under the stairs.
a=Canvas(64,64);a.r(1,18,62,46,0);a.r(7,12,50,52,3);a.r(11,8,42,56,4);a.r(16,5,32,59,4);a.r(20,9,24,55,0);a.r(14,15,36,49,0);a.r(8,59,48,5,2);a.save('under_stairs.png')
# A readable double entrance door, 64 px wide.
a=Canvas(64,64);a.r(0,0,64,64,0);a.r(3,3,58,59,6);a.r(6,6,52,55,2)
for x in (8,33):
 a.r(x,8,23,51,4);a.r(x+3,11,17,19,3);a.r(x+3,34,17,20,3);a.r(x+5,13,13,15,2);a.r(x+5,36,13,16,2)
a.r(29,5,4,56,1);a.r(26,31,2,4,29);a.r(36,31,2,4,29);a.save('front_door.png')
# A framed portrait in cool colors.
a=Canvas(32,48);a.r(2,1,28,46,0);a.r(4,3,24,42,28);a.r(6,5,20,38,29);a.r(8,7,16,34,1);a.oval(16,20,5,7,7);a.r(11,14,10,4,2);a.poly([(11,27),(21,27),(23,37),(9,37)],4);a.save('portrait.png')
# Rug tiles: 3x3 scalable with stitched borders and corners.
p=n.p+[T]*(256*128)
def t(i,x,y,w,h,c):n.rect(p,256,(i%8)*32+x,(i//8)*32+y,w,h,c)
for row in range(3):
 for col in range(3):
  i=32+row*3+col;t(i,0,0,32,32,11)
  if row==0:t(i,0,0,32,3,13);t(i,0,5,32,1,14)
  if row==2:t(i,0,29,32,3,13);t(i,0,26,32,1,14)
  if col==0:t(i,0,0,3,32,13);t(i,5,0,1,32,14)
  if col==2:t(i,29,0,3,32,13);t(i,26,0,1,32,14)
  if row==1 and col==1:
   for x,y in [(5,8),(25,22)]:t(i,x,y,2,1,12)
n.png(R/'tilesets/mansion_composition.png',256,256,p)
n.save(R/'tilesets/mansion_composition.tsj',(json.dumps(dict(type='tileset',version='1.10',name='mansion_composition',tilewidth=32,tileheight=32,tilecount=64,columns=8,image='mansion_composition.png',imagewidth=256,imageheight=256,margin=0,spacing=0),indent=2)+'\n').encode())
print('Composition PNG/TSJ generated; existing files preserved unless --force.')
# 32x48 characters: authored frame by frame. Ground contact remains at y=46.
def character(red,direction,frame):
 a=Canvas(32,48); breathing=(frame==1 and red); lift=1 if breathing else 0
 # Flat contact shadow is kept out of sprite; boots stay fixed on every frame.
 step=frame if not red else 0
 for x,shift in ((9,1 if step==1 else 0),(18,1 if step==2 else 0)):
  a.r(x,37-shift,5,7+shift,0);a.r(x+1,38-shift,3,6,23);a.r(x-1,44,7,3,0);a.r(x,44,6,2,3)
 # Silhouette, coat or dress and sleeves.
 a.poly([(10,21-lift),(21,21-lift),(25,25-lift),(24,34),(26,40),(6,40),(8,34),(7,25-lift)],0)
 a.poly([(11,23-lift),(21,23-lift),(23,27-lift),(22,34),(24,39),(8,39),(10,34),(9,27-lift)],23 if red else 3)
 a.r(12,24-lift,9,11,24 if red else 4);a.r(9,36,14,2,24 if red else 2)
 a.r(7,26-lift,3,9,2);a.r(23,26-lift,3,9,2);a.r(7,34-lift,3,3,21);a.r(23,34-lift,3,3,21)
 # Dark hair mass behind the face.
 hair=18 if red else 2; deep=17 if red else 0; shine=19 if red else 4
 a.poly([(9,5),(13,2),(20,2),(24,5),(26,10),(25,24),(22,29),(9,28),(6,24),(6,10)],deep)
 a.poly([(9,6),(13,3),(20,3),(24,7),(24,21),(22,25),(9,25),(7,21),(7,10)],hair)
 if red:
  a.poly([(7,13),(10,16),(10,28),(7,31),(5,28),(5,20)],deep);a.poly([(22,13),(25,12),(27,19),(27,28),(24,31),(21,28)],deep)
  a.r(7,18,2,10,18);a.r(24,18,2,10,19)
 if direction==1:
  a.poly([(9,8),(12,5),(21,5),(24,9),(23,21),(20,24),(11,24),(8,20)],hair)
  a.r(10,8,10,2,shine);a.r(21,11,2,9,deep);a.r(12,24,8,3,2)
 else:
  # Face with ears and hair fringe. Side views retain a narrower visible face.
  a.poly([(10,10),(21,10),(23,13),(23,19),(20,23),(12,23),(9,20),(9,13)],21)
  a.r(9,15,2,4,20);a.r(22,15,2,4,20);a.r(12,20,8,2,20)
  a.poly([(8,10),(10,6),(14,5),(22,6),(24,10),(23,13),(19,11),(16,13),(12,12),(10,14),(8,13)],hair)
  a.r(10,7,8,2,shine);a.r(19,8,3,2,shine)
  blink=red and frame==2
  a.r(11,16,3,1 if blink else 2,0);a.r(19,16,3,1 if blink else 2,0)
  if direction==2:a.r(20,16,2,2,21)
  if direction==3:a.r(11,16,2,2,21)
  a.r(15,20,2,1,28)
 # Collar and dress/coat details.
 a.poly([(11,23-lift),(13,25-lift),(15,27-lift),(12,27-lift)],26)
 a.poly([(21,23-lift),(19,25-lift),(17,27-lift),(20,27-lift)],26)
 a.r(15,28-lift,2,2,8);a.r(15,32-lift,2,2,8)
 if red:a.r(10,34,12,2,5)
 return a
idle=Canvas(128,48)
for f in range(4):
 part=character(True,0,f)
 for yy in range(48):idle.p[yy*128+f*32:yy*128+(f+1)*32]=part.p[yy*32:(yy+1)*32]
n.png(R/'characters/redhead_composition_idle.png',128,48,idle.p)
walk=Canvas(96,192)
for d in range(4):
 for f in range(3):
  part=character(False,d,f)
  for yy in range(48):walk.p[(d*48+yy)*96+f*32:(d*48+yy)*96+(f+1)*32]=part.p[yy*32:(yy+1)*32]
n.png(R/'characters/max_composition_walk.png',96,192,walk.p)
