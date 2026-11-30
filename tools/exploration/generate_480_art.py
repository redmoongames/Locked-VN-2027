#!/usr/bin/env python3
"""Native-resolution pixel-art assets for the 480x270 study.
Writes a separate art set; never overwrites existing assets without --force.
The generator is source artwork: maps are not touched.
"""
import importlib.util, json, sys
from pathlib import Path
args=sys.argv[:];force='--force' in args;sys.argv=[sys.argv[0]]
spec=importlib.util.spec_from_file_location('comp',Path(__file__).with_name('generate_composition_assets.py'));c=importlib.util.module_from_spec(spec);spec.loader.exec_module(c);sys.argv=args
n=c.n;n.FORCE=force;Canvas=c.Canvas;R=n.R;T=n.T
# Indexed color ramps, shared with the GPL file and validator.
extra=['141329','1c1c36','292a49','363958','4a4d68','636a80','818b9c','a4b3bb','31202c','49313a','664550','88646a','ad8d86','d1b9a6','243b3b','34564e','4e7160','73917a','aa7657','d2986a','e5bd91','c95e36','e88b4e','f0b873']
base=len(n.C)
for code in extra:n.C.append(tuple(bytes.fromhex(code))+(255,))
DARK,INK,WALL,WALL2,MOULD,BLUE1,BLUE2,ICE,WOOD0,WOOD1,WOOD2,WOOD3,WOOD4,CREAM,LEAF0,LEAF1,LEAF2,LEAF3,SKIN0,SKIN1,SKIN2,HAIR0,HAIR1,HAIR2=range(base,base+len(extra))
gpl='GIMP Palette\nName: Mansion 480 Art\nColumns: 8\n#\n'+''.join('%d %d %d\t%s\n'%(*color[:3],format(i,'02d')) for i,color in enumerate(n.C))
n.save(R/'palettes/mansion_480_art.gpl',gpl.encode())
# The tile IDs 1..26 remain compatible with the existing interaction drawing.
p=[T]*(128*128)
def tile(i,x,y,w,h,col):n.rect(p,128,(i%8)*16+x,(i//8)*16+y,w,h,col)
def point(i,x,y,col):tile(i,x,y,1,1,col)
# Cool, low-contrast floorboards; broad horizontal planks stay subordinate to characters.
for i in range(4):
 tile(i,0,0,16,16,3)
 for y in (0,8):
  tile(i,0,y,16,1,2);tile(i,0,y+1,16,1,3)
  if (i+y//8)%2==0:tile(i,0,y+1,1,7,2)
  else:tile(i,8,y+1,1,7,2)
  if i==2:tile(i,4,y+4,2,1,4)
# Wall crest, panel and side wall in a unified cool navy/purple palette.
for i in (4,5,6):
 tile(i,0,0,16,16,WALL if i==5 else INK)
 if i==5:
  for x,y in ((3,4),(11,4),(7,10)):
   point(i,x,y,MOULD);point(i,x-1,y+1,WALL2);point(i,x+1,y+1,WALL2);point(i,x,y+2,WALL2)
  tile(i,0,12,16,1,WOOD2);tile(i,0,13,16,3,INK)
 else:
  tile(i,0,1,16,2,MOULD);tile(i,0,4,16,1,DARK);tile(i,0,13,16,2,BLUE1)
# Corridor doors and pickup glyph maintain existing GIDs 11, 12, 26.
for i in (10,11):
 tile(i,0,0,16,16,INK);tile(i,1,1,14,15,BLUE1);tile(i,3,2,10,14,DARK)
 if i==11:
  tile(i,4,3,8,13,WOOD1);tile(i,5,4,6,5,WOOD2);tile(i,5,10,6,5,WOOD0);tile(i,10,9,1,2,29)
for x,y,w,h,col in [(2,5,5,5,29),(3,6,3,3,INK),(7,7,7,1,29),(11,8,1,2,29),(13,8,1,2,29)]:tile(25,x,y,w,h,col)
# Rug nine-slice with double border and repeated woven ornament.
for i in range(16,25):
 k=i-16;row=k//3;col=k%3;tile(i,0,0,16,16,WALL)
 for y in range(1,16,4):
  for x in range((y//4%2)*4+1,16,8):point(i,x,y,WALL2)
 if row==0:
  tile(i,0,0,16,1,WOOD3);tile(i,0,2,16,1,MOULD);tile(i,0,5,16,1,BLUE1)
 if row==2:
  tile(i,0,15,16,1,WOOD3);tile(i,0,13,16,1,MOULD);tile(i,0,10,16,1,BLUE1)
 if col==0:
  tile(i,0,0,1,16,WOOD3);tile(i,2,0,1,16,MOULD);tile(i,5,0,1,16,BLUE1)
 if col==2:
  tile(i,15,0,1,16,WOOD3);tile(i,13,0,1,16,MOULD);tile(i,10,0,1,16,BLUE1)
# Optional ornamental rug center as four tiles.
for i in range(32,36):
 tile(i,0,0,16,16,WALL)
 q=i-32
 for y in range(16):
  for x in range(16):
   gx=x+(q%2)*16;gy=y+(q//2)*16;dx=abs(gx-15.5);dy=abs(gy-15.5)
   if (abs(dx+dy-12)<0.8 or (dx<1 and dy<12) or (dy<1 and dx<12)) and (x+y)%2==0:point(i,x,y,MOULD)
   elif (x+2*y)%19==0:point(i,x,y,WALL2)
n.png(R/'tilesets/mansion_480_art.png',128,128,p)
n.save(R/'tilesets/mansion_480_art.tsj',(json.dumps(dict(type='tileset',version='1.10',name='mansion_480_art',tilewidth=16,tileheight=16,tilecount=64,columns=8,image='mansion_480_art.png',imagewidth=128,imageheight=128,margin=0,spacing=0),indent=2)+'\n').encode())
def out(a,name):n.png(R/'objects'/('art480_'+name+'.png'),a.w,a.h,a.p)
# Window with moon, muntins, curtain folds and tassels. 32 x 48.
a=Canvas(32,48);a.r(0,0,32,47,INK);a.r(2,2,28,43,WOOD2);a.r(4,3,24,39,DARK);a.r(6,4,20,36,WALL2)
a.r(7,5,18,34,BLUE1);a.oval(19,11,3,3,ICE);a.r(16,4,2,36,INK);a.r(6,16,20,2,INK);a.r(6,28,20,2,INK)
a.poly([(0,1),(7,1),(8,13),(6,27),(3,38),(1,43),(0,43)],WOOD0);a.poly([(2,3),(6,3),(6,16),(4,29),(2,36)],WOOD2)
a.poly([(32,1),(25,1),(24,13),(26,27),(29,38),(31,43),(32,43)],WOOD0);a.poly([(30,3),(26,3),(26,16),(28,29),(30,36)],WOOD2)
a.r(0,0,32,2,WOOD3);a.r(1,1,30,1,WOOD4);a.r(0,43,32,2,BLUE1);a.r(2,45,28,2,INK);a.r(1,26,6,2,29);a.r(25,26,6,2,29);out(a,'window')
# Framed mirror, glints and gold finials.
a=Canvas(24,36);a.oval(12,18,10,16,INK);a.oval(12,18,9,15,WOOD2);a.oval(12,18,8,14,29);a.oval(12,18,6,12,INK);a.oval(12,18,5,11,BLUE1)
for j in range(6):a.r(8+j,20-j,1,2,BLUE2)
a.r(10,0,4,2,29);a.r(8,2,8,1,WOOD4);a.r(10,33,4,2,29);out(a,'mirror')
# Console with mouldings, drawers, legs, drape and candle.
a=Canvas(48,32);a.r(0,8,48,4,INK);a.r(2,7,44,2,WOOD3);a.r(4,6,40,1,WOOD4);a.r(3,12,42,12,INK);a.r(5,13,38,9,WOOD1)
for x in (7,25):a.r(x,14,16,7,WOOD2);a.r(x+1,15,14,5,WOOD1);a.r(x+7,17,2,1,29)
for x in (5,40):a.r(x,23,3,7,INK);a.r(x+1,23,1,6,WOOD3);a.r(x-1,29,5,2,WOOD0)
a.poly([(13,7),(30,7),(28,12),(22,16),(16,12)],CREAM);a.r(17,8,10,1,ICE)
a.r(5,5,6,2,29);a.r(7,1,2,4,CREAM);a.r(7,0,2,1,30);out(a,'console')
# Coat hanger, hooks, long shaded coat.
a=Canvas(24,44);a.r(10,4,4,34,INK);a.r(11,4,2,34,WOOD3);a.oval(12,3,2,3,WOOD4)
a.poly([(11,11),(6,11),(4,8),(4,6),(3,6),(3,10),(6,13),(11,13)],WOOD3);a.poly([(13,11),(18,11),(20,8),(20,6),(21,6),(21,10),(18,13),(13,13)],WOOD3)
a.poly([(11,36),(8,37),(4,41),(4,43),(7,43),(11,39),(13,39),(17,43),(20,43),(20,41),(16,37),(13,36)],WOOD3)
a.poly([(14,12),(17,12),(20,16),(20,29),(18,32),(14,30),(13,24)],INK);a.poly([(15,13),(17,13),(19,17),(19,29),(17,30),(15,27)],BLUE1);a.r(17,18,1,2,ICE);out(a,'coat')
# Deep stairwell, blue-violet stair carpet and capped rails.
a=Canvas(32,64);a.r(0,0,32,64,INK);a.r(3,0,26,61,DARK);a.r(6,1,20,58,WOOD0);a.r(8,1,16,58,WALL)
for y in range(3,58,6):a.r(7,y,18,1,WOOD3);a.r(7,y+1,18,1,WALL2)
for x in (1,28):a.r(x,2,3,57,BLUE1);a.r(x+1,2,1,57,BLUE2);a.oval(x+1,5,2,3,BLUE2);a.oval(x+1,55,2,3,BLUE2)
a.r(5,60,22,3,INK);out(a,'stairs')
# Matching dark arch for under stair.
a=Canvas(32,32);a.r(0,10,32,22,INK);a.r(2,6,28,26,MOULD);a.r(5,3,22,29,BLUE1);a.r(8,1,16,31,BLUE2);a.r(7,7,18,25,INK);a.r(4,12,24,20,INK);a.r(2,29,28,3,DARK);out(a,'arch')
# Chair with rounded arms, buttoned back, trim and feet.
a=Canvas(32,32);a.poly([(5,5),(9,2),(22,2),(27,5),(29,20),(27,27),(5,27),(3,20)],INK);a.r(6,5,20,18,WOOD2);a.r(7,4,18,16,WOOD3);a.r(9,6,14,11,WOOD2)
for x,y in ((11,9),(16,9),(21,9),(13,13),(19,13)):a.r(x,y,1,1,WOOD0)
a.r(5,18,22,8,INK);a.r(7,18,18,6,WOOD3);a.r(8,18,16,1,WOOD4)
for x in (3,25):a.r(x,15,4,11,WOOD2);a.r(x+1,15,2,7,WOOD4);a.r(x+2,25,2,5,WOOD1)
out(a,'chair')
# Potted plant in cool desaturated green.
a=Canvas(24,32);a.oval(12,22,7,2,INK);a.poly([(5,22),(19,22),(17,30),(7,30)],INK);a.poly([(6,23),(18,23),(16,29),(8,29)],BLUE1);a.r(8,25,8,1,BLUE2)
for x,y in ((3,10),(6,5),(11,2),(16,5),(20,10),(2,15),(21,15)):
 a.poly([(12,23),(x-2,y+3),(x,y),(x+2,y+3)],LEAF0);a.poly([(12,21),(x-1,y+3),(x,y+1),(x+1,y+4)],LEAF2)
a.r(11,7,1,16,LEAF3);out(a,'plant')
# Double front door with arched lintel and panels.
a=Canvas(32,32);a.r(0,4,32,28,INK);a.r(2,2,28,30,BLUE1);a.r(5,0,22,3,BLUE2);a.r(4,5,24,27,DARK)
for x in (5,17):
 a.r(x,6,10,25,WOOD2);a.r(x+1,7,8,23,WOOD0);a.r(x+2,8,6,8,WOOD1);a.r(x+2,19,6,9,WOOD1);a.r(x+8,17,1,2,29)
a.r(15,4,2,28,INK);out(a,'door')
# A pickup-sized key: one source pixel equals one world pixel.
a=Canvas(8,8);a.oval(2,3,2,2,29);a.r(2,3,1,1,INK);a.r(4,3,4,1,29);a.r(6,4,1,2,29);a.r(7,4,1,1,29);out(a,'key')
# Wall candles are separate decorations, not light baked into walls.
a=Canvas(12,20);a.r(4,13,4,4,WOOD2);a.r(3,12,6,2,29);a.r(5,5,2,7,CREAM);a.r(5,3,2,2,30);a.r(4,1,4,2,29);a.r(5,0,2,1,30);a.r(2,17,8,1,WOOD3);out(a,'sconce')
# A small framed portrait and side table enhance composition.
a=Canvas(20,24);a.r(0,0,20,24,INK);a.r(1,1,18,22,WOOD3);a.r(3,3,14,18,DARK);a.oval(10,10,3,4,BLUE1);a.r(7,7,6,2,INK);a.poly([(7,14),(13,14),(15,20),(5,20)],BLUE1);out(a,'portrait')
a=Canvas(16,16);a.oval(8,5,7,3,INK);a.oval(8,4,6,2,WOOD3);a.r(7,7,2,6,WOOD2);a.r(4,13,8,2,WOOD1);out(a,'sidetable')
# Characters: native 24x32, four directions, stable foot anchor.
def person(red,direction,frame):
 a=Canvas(24,32);breath=1 if red and frame==1 else 0
 deep=HAIR0 if red else INK;mid=HAIR1 if red else WALL2;hi=HAIR2 if red else BLUE1
 # legs and boots: feet remain on same baseline, with actual alternating leg poses.
 left=1 if not red and frame==1 else 0;right=1 if not red and frame==2 else 0
 for x,lift in ((7,left),(14,right)):
  a.r(x,24-lift,4,6+lift,INK);a.r(x+1,25-lift,2,4,WOOD0 if red else WALL);a.r(x-1,29,6,2,INK);a.r(x,29,4,1,WOOD2)
 # coat/dress body, sleeves, hands, edge highlights
 a.poly([(7,14-breath),(17,14-breath),(19,17-breath),(19,23),(20,27),(4,27),(5,23),(5,17-breath)],INK)
 a.poly([(7,16-breath),(17,16-breath),(18,19-breath),(18,24),(19,26),(5,26),(6,24),(6,19-breath)],WALL2)
 a.r(7,18-breath,10,7,WALL);a.r(5,19-breath,2,5,BLUE1);a.r(17,19-breath,2,5,BLUE1);a.r(5,23-breath,2,2,SKIN1);a.r(17,23-breath,2,2,SKIN1)
 if red:a.r(6,25,12,1,BLUE1);a.r(8,26,8,1,CREAM)
 else:a.r(11,19,2,7,INK);a.r(9,19,1,2,BLUE2)
 # hair silhouette and back hair strands
 a.poly([(7,3),(10,1),(15,1),(19,4),(20,9),(19,17),(17,20),(7,20),(4,16),(4,9)],deep)
 a.poly([(7,4),(10,2),(15,2),(18,5),(19,9),(18,16),(16,18),(7,18),(5,15),(5,9)],mid)
 if red:
  a.poly([(5,10),(8,13),(8,22),(5,23),(4,20),(4,13)],deep);a.poly([(16,10),(19,9),(20,14),(20,21),(18,23),(16,21)],deep)
  a.r(5,14,1,6,hi);a.r(18,13,1,7,mid)
 if direction==1:
  a.r(7,7,10,10,mid);a.r(8,6,7,2,hi);a.r(7,16,9,1,deep)
 else:
  a.poly([(7,7),(17,7),(18,10),(17,15),(15,17),(9,17),(7,15),(6,10)],SKIN1)
  a.r(8,14,8,2,SKIN0);a.r(8,10,8,3,SKIN2)
  a.poly([(5,8),(7,5),(10,3),(15,3),(18,6),(18,9),(15,8),(13,10),(10,9),(7,11),(5,10)],mid)
  a.r(8,5,6,1,hi);a.r(15,6,2,1,hi)
  blink=red and frame==2
  a.r(8,11,2,1 if blink else 2,INK);a.r(14,11,2,1 if blink else 2,INK)
  if direction==2:a.r(14,11,2,2,SKIN2)
  if direction==3:a.r(8,11,2,2,SKIN2)
  a.r(11,15,2,1,WOOD2)
 a.r(8,17-breath,2,2,CREAM);a.r(14,17-breath,2,2,CREAM);a.r(11,19-breath,2,2,ICE)
 return a
idle=Canvas(96,32)
for f in range(4):
 a=person(True,0,f)
 for y in range(32):idle.p[y*96+f*24:y*96+(f+1)*24]=a.p[y*24:(y+1)*24]
n.png(R/'characters/redhead_480_art_idle.png',96,32,idle.p)
walk=Canvas(72,128)
for d in range(4):
 for f in range(3):
  a=person(False,d,f)
  for y in range(32):walk.p[(d*32+y)*72+f*24:(d*32+y)*72+(f+1)*24]=a.p[y*24:(y+1)*24]
n.png(R/'characters/max_480_art_walk.png',72,128,walk.p)
print('480 art set written; existing files retained unless --force.')
