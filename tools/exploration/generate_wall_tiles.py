#!/usr/bin/env python3
"""Create a separate 16px wall tileset. Existing images/maps are never touched."""
import importlib.util, json, sys
from pathlib import Path
args=sys.argv[:];force='--force' in args;sys.argv=[sys.argv[0]]
spec=importlib.util.spec_from_file_location('art',Path(__file__).with_name('generate_480_art.py'));art=importlib.util.module_from_spec(spec);spec.loader.exec_module(art);sys.argv=args
n=art.n;n.FORCE=force;R=n.R;C=art.Canvas
DARK,INK,WALL,WALL2,MOULD,BLUE1,BLUE2=art.DARK,art.INK,art.WALL,art.WALL2,art.MOULD,art.BLUE1,art.BLUE2
WOOD1,WOOD2,WOOD3=art.WOOD1,art.WOOD2,art.WOOD3
W=64;p=[n.T]*(W*64)
def pixel(i,x,y,w,h,color):n.rect(p,W,(i%4)*16+x,(i//4)*16+y,w,h,color)
def fill(i,color):pixel(i,0,0,16,16,color)
def cap(i):
 fill(i,INK);pixel(i,0,1,16,2,MOULD);pixel(i,0,3,16,1,DARK);pixel(i,0,12,16,2,DARK);pixel(i,0,14,16,2,WOOD1)
def wallpaper(i):
 fill(i,WALL)
 for x,y in ((3,3),(11,3),(7,8)):
  pixel(i,x,y,1,1,MOULD);pixel(i,x-1,y+1,3,1,WALL2);pixel(i,x,y+2,1,1,WALL2)
 pixel(i,0,11,16,1,WOOD2);pixel(i,0,12,16,2,DARK);pixel(i,0,14,16,2,BLUE1)
def west(i):
 fill(i,INK);pixel(i,1,0,2,16,MOULD);pixel(i,3,0,1,16,DARK);pixel(i,10,0,2,16,DARK);pixel(i,12,0,2,16,BLUE1);pixel(i,14,0,2,16,WALL2)
def east(i):
 fill(i,INK);pixel(i,1,0,2,16,WALL2);pixel(i,3,0,2,16,BLUE1);pixel(i,5,0,2,16,DARK);pixel(i,12,0,1,16,DARK);pixel(i,13,0,2,16,MOULD)
def south(i):
 fill(i,INK);pixel(i,0,0,16,2,WALL2);pixel(i,0,2,16,2,BLUE1);pixel(i,0,4,16,2,DARK);pixel(i,0,12,16,1,MOULD);pixel(i,0,13,16,2,DARK)
# North cap, north face, four corner pieces, left/right side, south and three variants.
cap(0);wallpaper(1)
cap(2);pixel(2,0,0,5,16,INK);pixel(2,1,0,2,16,MOULD);pixel(2,3,0,1,16,DARK);pixel(2,12,12,4,4,WOOD1)
cap(3);pixel(3,11,0,5,16,INK);pixel(3,13,0,2,16,MOULD);pixel(3,12,0,1,16,DARK);pixel(3,0,12,4,4,WOOD1)
west(4);pixel(4,12,0,4,12,WALL);pixel(4,12,11,4,1,WOOD2);pixel(4,12,12,4,2,DARK);pixel(4,12,14,4,2,BLUE1)
east(5);pixel(5,0,0,4,12,WALL);pixel(5,0,11,4,1,WOOD2);pixel(5,0,12,4,2,DARK);pixel(5,0,14,4,2,BLUE1)
west(6);east(7);south(8)
west(9);pixel(9,0,0,16,2,WALL2);pixel(9,0,2,16,2,BLUE1);pixel(9,0,4,16,2,DARK);pixel(9,0,12,16,1,MOULD);pixel(9,0,13,16,2,DARK);pixel(9,1,6,2,6,MOULD)
east(10);pixel(10,0,0,16,2,WALL2);pixel(10,0,2,16,2,BLUE1);pixel(10,0,4,16,2,DARK);pixel(10,0,12,16,1,MOULD);pixel(10,0,13,16,2,DARK);pixel(10,13,6,2,6,MOULD)
west(11);pixel(11,1,5,2,3,BLUE1);pixel(11,12,5,2,3,MOULD)
east(12);pixel(12,13,5,2,3,BLUE1);pixel(12,3,5,2,3,MOULD)
south(13);pixel(13,4,0,8,1,BLUE1)
# West/east inner wall returns for building future openings.
west(14);pixel(14,8,3,8,2,WOOD3);pixel(14,8,11,8,2,WOOD3)
east(15);pixel(15,0,3,8,2,WOOD3);pixel(15,0,11,8,2,WOOD3)
names=['north_cap','north_face','north_west_cap','north_east_cap','north_west_join','north_east_join','west','east','south','south_west','south_east','west_pillar','east_pillar','south_variation','west_return','east_return']
n.png(R/'tilesets/mansion_480_walls.png',64,64,p)
ts=dict(type='tileset',version='1.10',name='mansion_480_walls',tilewidth=16,tileheight=16,tilecount=16,columns=4,image='mansion_480_walls.png',imagewidth=64,imageheight=64,margin=0,spacing=0,tiles=[dict(id=i,properties=[dict(name='role',type='string',value=name)]) for i,name in enumerate(names)])
n.save(R/'tilesets/mansion_480_walls.tsj',(json.dumps(ts,indent=2)+'\n').encode())
print('Wall tileset created; existing files kept unless --force.')
