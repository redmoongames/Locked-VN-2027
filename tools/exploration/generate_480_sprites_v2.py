#!/usr/bin/env python3
"""Native 480px character and furnishing sprites. Existing outputs are preserved."""
import importlib.util, sys
from pathlib import Path
args=sys.argv[:];force='--force' in args;sys.argv=[sys.argv[0]]
spec=importlib.util.spec_from_file_location('art',Path(__file__).with_name('generate_480_art.py'));art=importlib.util.module_from_spec(spec);spec.loader.exec_module(art);sys.argv=args
n=art.n;n.FORCE=force;R=n.R;Canvas=art.Canvas
DARK,INK,WALL,WALL2,MOULD,BLUE1,BLUE2,ICE=art.DARK,art.INK,art.WALL,art.WALL2,art.MOULD,art.BLUE1,art.BLUE2,art.ICE
WOOD0,WOOD1,WOOD2,WOOD3,WOOD4,CREAM=art.WOOD0,art.WOOD1,art.WOOD2,art.WOOD3,art.WOOD4,art.CREAM
LEAF0,LEAF1,LEAF2,LEAF3=art.LEAF0,art.LEAF1,art.LEAF2,art.LEAF3
SKIN0,SKIN1,SKIN2,HAIR0,HAIR1,HAIR2=art.SKIN0,art.SKIN1,art.SKIN2,art.HAIR0,art.HAIR1,art.HAIR2
# Palette indices describe a single world pixel; no resampling or antialiasing.
def out(a,name):n.png(R/'objects'/('sprite480_v2_'+name+'.png'),a.w,a.h,a.p)
def dot(a,x,y,color):a.r(x,y,1,1,color)
# Window: wider silhouette, recessed multi-pane glass and folded drapes.
a=Canvas(40,56)
a.r(0,0,40,2,INK);a.r(1,2,38,2,WOOD3);a.r(3,4,34,46,INK);a.r(6,5,28,43,WOOD2);a.r(8,7,24,39,DARK);a.r(10,8,20,37,WALL2)
a.r(11,9,18,35,BLUE1);a.r(12,10,16,33,4);a.oval(23,15,3,3,ICE);a.r(13,30,3,1,BLUE1);a.r(12,32,5,2,WALL2);a.r(25,35,2,2,WALL2)
a.r(19,8,2,37,INK);a.r(10,19,20,2,INK);a.r(10,31,20,2,INK)
a.poly([(1,3),(10,3),(10,17),(8,28),(6,36),(3,46),(1,48)],WOOD0);a.poly([(2,5),(6,5),(7,17),(5,30),(2,41)],WOOD2);a.r(3,8,1,16,WOOD3)
a.poly([(39,3),(30,3),(30,17),(32,28),(34,36),(37,46),(39,48)],WOOD0);a.poly([(38,5),(34,5),(33,17),(35,30),(38,41)],WOOD2);a.r(36,8,1,16,WOOD3)
a.r(2,30,6,2,29);a.r(32,30,6,2,29);a.r(1,48,38,2,MOULD);a.r(0,50,40,2,INK);a.r(3,51,34,2,BLUE1);out(a,'window')
# Ornate rounded mirror with broken highlights and mount.
a=Canvas(24,36);a.oval(12,18,11,16,INK);a.oval(12,18,9,15,WOOD1);a.oval(12,18,8,14,29);a.oval(12,18,7,13,WOOD2);a.oval(12,18,6,12,INK);a.oval(12,18,5,11,BLUE1)
for x,y in ((8,21),(9,20),(10,19),(11,18),(12,17),(13,16),(14,15)):a.r(x,y,1,2,BLUE2)
a.r(9,0,6,2,WOOD3);a.r(11,0,2,1,29);a.r(8,2,8,1,29);a.r(9,33,6,2,WOOD3);a.r(11,34,2,2,29);out(a,'mirror')
# Console sideboard: bevelled top, panel fronts, carved apron, legs and candle.
a=Canvas(64,36);a.poly([(4,7),(60,7),(63,10),(1,10)],WOOD3);a.r(4,7,56,1,WOOD4);a.r(0,10,64,3,INK);a.r(3,13,58,12,WOOD0);a.r(4,13,56,1,WOOD3)
for x in (6,33):
 a.r(x,15,25,8,INK);a.r(x+1,16,23,6,WOOD2);a.r(x+2,17,21,4,WOOD1);a.r(x+11,18,3,2,29)
a.poly([(4,25),(60,25),(57,28),(39,28),(36,30),(28,30),(25,28),(7,28)],WOOD2);a.r(29,27,6,1,WOOD4)
for x in (5,55):a.r(x,25,4,8,INK);a.r(x+1,26,2,7,WOOD3);a.r(x-1,33,6,2,WOOD1)
a.poly([(17,8),(38,8),(37,12),(32,16),(27,17),(22,14),(18,12)],CREAM)
for x,y in ((20,10),(22,12),(25,13),(28,14),(31,13),(34,11)):dot(a,x,y,ICE)
a.r(5,6,8,2,29);a.r(7,2,4,4,CREAM);a.r(8,0,2,2,30);a.r(8,3,1,2,ICE);out(a,'console')
# Coat stand: asymmetric hooks, shaped coat, clear cross pieces and feet.
a=Canvas(28,48);a.r(12,6,4,35,INK);a.r(13,5,2,36,WOOD3);a.oval(14,4,3,3,WOOD4);a.r(13,1,2,2,29)
a.poly([(13,14),(7,14),(4,12),(3,9),(4,7),(3,7),(2,9),(2,12),(6,16),(13,16)],WOOD3)
a.poly([(15,14),(21,14),(24,12),(25,9),(24,7),(25,7),(26,9),(26,12),(22,16),(15,16)],WOOD3)
a.poly([(13,38),(9,39),(5,43),(4,46),(7,47),(11,42),(13,41),(15,41),(19,46),(22,47),(24,45),(19,40),(15,38)],WOOD2)
a.poly([(16,15),(19,15),(22,19),(23,30),(22,35),(19,37),(15,35),(14,28)],INK);a.poly([(16,16),(19,17),(21,20),(21,31),(19,34),(16,33),(15,27)],BLUE1);a.r(17,20,2,8,4);a.r(19,22,1,1,ICE);out(a,'coat')
# Upholstered chair with arms, tufting and feet; 32x40.
a=Canvas(32,40);a.poly([(6,6),(9,3),(22,3),(26,6),(28,13),(27,27),(5,27),(4,13)],INK)
a.poly([(7,7),(10,5),(21,5),(25,7),(26,13),(25,25),(7,25),(6,13)],WOOD2);a.poly([(9,8),(11,6),(20,6),(23,8),(24,13),(23,21),(9,21),(8,13)],WOOD3)
for x,y in ((12,10),(18,10),(10,14),(15,14),(20,14),(12,18),(18,18)):dot(a,x,y,WOOD0)
a.r(5,21,22,9,INK);a.r(7,21,18,7,WOOD3);a.r(8,21,16,1,WOOD4);a.r(8,27,16,1,WOOD1)
for x in (2,25):a.oval(x+2,20,3,5,INK);a.r(x+1,17,4,8,WOOD2);a.r(x+2,17,2,5,WOOD4);a.r(x+2,28,3,8,INK);a.r(x+3,29,1,6,WOOD3)
a.r(7,35,3,2,WOOD0);a.r(22,35,3,2,WOOD0);out(a,'chair')
# Fern with pointed leaves and veining over a ceramic pot.
a=Canvas(32,40)
for x,y in ((4,13),(7,7),(12,3),(17,2),(22,6),(27,12),(3,19),(28,19)):
 a.poly([(16,29),(x-2,y+5),(x,y),(x+3,y+3)],LEAF0);a.poly([(16,27),(x-1,y+5),(x,y+2),(x+1,y+5)],LEAF2)
 a.r(x,y+3,1,2,LEAF3)
a.r(15,10,2,20,LEAF1);a.oval(16,28,8,2,INK);a.poly([(8,28),(24,28),(22,37),(19,39),(13,39),(10,37)],INK);a.poly([(10,29),(22,29),(20,36),(12,36)],BLUE1);a.r(11,31,10,2,BLUE2);a.r(13,35,6,1,ICE);out(a,'plant')
# Full-height door frames: actual 16x32 source, no non-uniform stretching.
for opened in (False,True):
 a=Canvas(16,32);a.r(0,0,16,32,INK);a.r(1,1,14,30,BLUE1);a.r(2,2,12,29,DARK)
 if opened:
  a.r(4,3,8,26,INK);a.r(3,28,10,2,WOOD3);a.r(3,3,2,24,WOOD2)
 else:
  a.r(3,3,10,26,WOOD1);a.r(4,4,8,11,WOOD2);a.r(5,5,6,9,WOOD0);a.r(4,17,8,10,WOOD2);a.r(5,18,6,8,WOOD0);a.r(10,16,1,2,29)
 a.r(0,0,16,2,MOULD);a.r(1,1,14,1,BLUE2);out(a,'door_open' if opened else 'door_closed')
# Build a detailed pixel silhouette; four genuinely distinct orientations.
def person(red,direction,frame):
 a=Canvas(24,32);deep=HAIR0 if red else INK;mid=HAIR1 if red else WALL2;shine=HAIR2 if red else BLUE1
 bob=1 if red and frame==1 else 0;left=1 if not red and frame==1 else 0;right=1 if not red and frame==2 else 0
 # Separate trouser legs and boots. Contact point stays at the same baseline.
 for x,lift in ((7,left),(14,right)):
  a.r(x,24-lift,4,5,INK);a.r(x+1,25-lift,2,3,WOOD0 if red else WALL);a.r(x-1,28,6,3,INK);a.r(x,29,5,1,WOOD2)
 # Layered coat or dress, collar, buttons and sleeves.
 a.poly([(7,14-bob),(17,14-bob),(20,17-bob),(19,24),(20,27),(4,27),(5,24),(4,17-bob)],INK)
 a.poly([(7,16-bob),(17,16-bob),(18,20-bob),(18,24),(19,26),(5,26),(6,24),(6,20-bob)],WALL2)
 a.poly([(8,17-bob),(16,17-bob),(17,24),(18,26),(6,26),(7,24)],WALL)
 a.r(6,19-bob,1,5,BLUE1);a.r(17,19-bob,1,5,BLUE1);a.r(5,22-bob,2,2,SKIN1);a.r(17,22-bob,2,2,SKIN1)
 if red:
  a.r(7,24,10,1,BLUE1);a.r(6,26,12,1,CREAM);a.r(8,27,8,1,BLUE2)
 else:
  a.r(11,19-bob,2,7,INK);a.r(9,19-bob,1,5,BLUE2);dot(a,14,22,29)
 # Hair: layered silhouette with a distinguishable side profile.
 a.poly([(6,5),(8,2),(11,1),(15,1),(19,4),(20,8),(19,15),(17,19),(7,19),(4,15),(4,9)],deep)
 a.poly([(6,6),(8,3),(11,2),(15,2),(18,5),(19,9),(18,15),(16,17),(7,17),(5,14),(5,9)],mid)
 if red:
  a.poly([(5,10),(8,12),(8,21),(5,23),(3,20),(4,13)],deep);a.poly([(16,10),(19,9),(20,15),(20,21),(18,23),(16,21)],deep)
  a.r(5,13,1,7,shine);a.r(18,13,1,7,mid);a.r(18,10,3,2,BLUE1)
 if direction==1:
  a.poly([(7,7),(9,5),(16,5),(18,8),(17,16),(15,18),(8,18),(6,14)],mid)
  a.r(8,5,7,1,shine);a.r(7,9,1,6,deep);a.r(15,9,1,7,deep)
 elif direction in (2,3):
  # Profile faces are mirrored around the frame centre.
  side=Canvas(24,32)
  side.poly([(7,8),(16,8),(18,11),(17,14),(15,17),(9,17),(7,15)],SKIN1);side.r(9,14,7,2,SKIN0);side.r(9,10,8,3,SKIN2)
  side.poly([(6,8),(8,5),(11,4),(16,5),(18,8),(16,10),(13,8),(11,10),(7,10)],mid);side.r(9,5,6,1,shine);side.r(14,11,2,2,INK);side.r(16,13,2,1,SKIN1)
  for yy in range(5,18):
   for xx in range(5,20):
    pixel=side.p[yy*24+xx]
    if pixel[3]:a.p[yy*24+(23-xx if direction==2 else xx)]=pixel
 else:
  a.poly([(7,8),(17,8),(18,10),(17,15),(15,17),(9,17),(7,15),(6,10)],SKIN1);a.r(8,14,8,2,SKIN0);a.r(8,10,8,3,SKIN2)
  a.poly([(5,8),(7,5),(10,3),(15,3),(18,6),(18,9),(15,8),(13,10),(10,9),(7,11),(5,10)],mid);a.r(8,5,6,1,shine);a.r(15,6,2,1,shine)
  blink=red and frame==2;a.r(8,11,2,1 if blink else 2,INK);a.r(14,11,2,1 if blink else 2,INK);a.r(11,15,2,1,WOOD2)
 if direction!=1:a.r(8,17-bob,2,2,CREAM);a.r(14,17-bob,2,2,CREAM);a.r(11,19-bob,2,2,ICE)
 return a
idle=Canvas(96,32)
for f in range(4):
 a=person(True,0,f)
 for y in range(32):idle.p[y*96+f*24:y*96+(f+1)*24]=a.p[y*24:(y+1)*24]
n.png(R/'characters/redhead_480_v2_idle.png',96,32,idle.p)
walk=Canvas(72,128)
for d in range(4):
 for f in range(3):
  a=person(False,d,f)
  for y in range(32):walk.p[(d*32+y)*72+f*24:(d*32+y)*72+(f+1)*24]=a.p[y*24:(y+1)*24]
n.png(R/'characters/max_480_v2_walk.png',72,128,walk.p)
print('Native v2 sprite assets generated; existing files kept unless --force.')
