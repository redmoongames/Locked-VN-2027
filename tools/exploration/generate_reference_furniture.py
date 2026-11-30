#!/usr/bin/env python3
"""Native-resolution furniture studies inspired by user-supplied sprite references."""
import importlib.util, sys
from pathlib import Path
args=sys.argv[:];force='--force' in args;sys.argv=[sys.argv[0]]
spec=importlib.util.spec_from_file_location('art',Path(__file__).with_name('generate_480_art.py'));art=importlib.util.module_from_spec(spec);spec.loader.exec_module(art);sys.argv=args
n=art.n;n.FORCE=force;R=n.R;Canvas=art.Canvas
DARK,INK,WALL,WALL2,MOULD,BLUE1,BLUE2,ICE=art.DARK,art.INK,art.WALL,art.WALL2,art.MOULD,art.BLUE1,art.BLUE2,art.ICE
WOOD0,WOOD1,WOOD2,WOOD3,WOOD4,CREAM=art.WOOD0,art.WOOD1,art.WOOD2,art.WOOD3,art.WOOD4,art.CREAM
def out(a,name):n.png(R/'objects'/('reference480_'+name+'.png'),a.w,a.h,a.p)
# Front armchair: rounded back, two large arms, a cushion and little feet.
a=Canvas(32,40)
a.poly([(6,8),(7,5),(10,3),(22,3),(25,5),(27,8),(27,17),(29,19),(29,30),(27,33),(5,33),(3,30),(3,19),(5,17),(5,8)],INK)
a.poly([(7,8),(8,6),(11,5),(21,5),(24,6),(25,9),(25,21),(7,21)],WALL2)
a.r(8,8,16,11,MOULD);a.r(9,7,14,1,BLUE1);a.r(9,19,14,2,INK)
for x,y in ((11,10),(16,10),(21,10),(13,14),(19,14)):a.r(x,y,1,1,WALL)
a.r(6,20,20,11,INK);a.r(8,21,16,8,WALL2);a.r(9,21,14,1,BLUE1);a.r(9,28,14,1,MOULD)
for x in (3,25):
 a.poly([(x,19),(x+2,17),(x+5,18),(x+5,29),(x+3,32),(x+1,31)],INK);a.r(x+1,19,4,10,WALL2);a.r(x+1,19,3,2,BLUE1);a.r(x+2,31,3,5,WOOD1)
a.r(7,35,4,2,WOOD2);a.r(21,35,4,2,WOOD2);out(a,'armchair')
# Tall standing clock: arched head, round dial, visible pendulum, two feet.
a=Canvas(24,56)
a.poly([(4,8),(6,4),(9,2),(15,2),(18,4),(20,8),(20,12),(19,14),(19,48),(21,50),(21,54),(3,54),(3,50),(5,48),(5,14),(4,12)],INK)
a.poly([(6,8),(8,5),(10,4),(14,4),(16,5),(18,8),(18,12),(17,14),(17,47),(19,50),(19,52),(5,52),(5,50),(7,47),(7,14),(6,12)],WOOD1)
a.poly([(7,8),(9,6),(10,5),(14,5),(16,6),(17,8),(17,12),(16,14),(8,14),(7,12)],WOOD3)
a.oval(12,10,5,5,DARK);a.oval(12,10,4,4,CREAM)
for x,y in ((12,7),(12,13),(9,10),(15,10)):a.r(x,y,1,1,WOOD1)
a.r(12,8,1,3,INK);a.r(10,10,3,1,INK)
a.r(8,17,8,23,INK);a.r(9,18,6,21,WALL);a.r(10,19,4,19,BLUE1);a.r(12,21,1,11,29);a.oval(12,33,2,2,29)
a.r(7,42,10,2,WOOD3);a.r(7,46,10,2,WOOD3);a.r(4,50,16,3,WOOD2);a.r(5,50,14,1,WOOD4);a.r(5,53,4,2,INK);a.r(15,53,4,2,INK);out(a,'clock')
# Slender standing lamp, light is supplied separately by the light layer.
a=Canvas(16,48);a.poly([(5,4),(6,2),(10,2),(11,4),(13,13),(3,13)],INK);a.poly([(6,5),(7,3),(9,3),(10,5),(11,12),(5,12)],CREAM);a.r(7,5,2,5,ICE);a.r(3,13,10,2,WOOD3);a.r(7,15,2,27,WOOD3);a.r(7,16,1,24,29);a.oval(8,43,5,2,INK);a.oval(8,43,4,1,WOOD3);a.r(5,45,6,1,INK);out(a,'floor_lamp')
# Low bookcase, with legible shelves/books and no baked lighting.
a=Canvas(48,48);a.r(1,1,46,43,INK);a.r(3,3,42,39,WOOD1);a.r(4,4,40,4,BLUE1);a.r(5,5,38,2,BLUE2);a.r(5,9,38,29,INK)
for y in (10,19,28):
 a.r(6,y,36,7,DARK)
 for x,col in ((7,WOOD3),(10,BLUE1),(13,WOOD2),(17,MOULD),(21,WOOD3),(24,BLUE2),(28,WOOD2),(32,MOULD),(36,WOOD3),(39,BLUE1)):
  a.r(x,y+1,2,5,col);a.r(x,y+2,2,1,WOOD4 if col==WOOD3 else col)
 a.r(5,y+7,38,2,WOOD3);a.r(5,y+7,38,1,WOOD4)
a.r(3,39,42,3,WOOD3);a.r(5,42,4,4,INK);a.r(39,42,4,4,INK);out(a,'bookcase')
print('Reference-inspired native sprites generated; existing files kept unless --force.')
