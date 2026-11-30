#!/usr/bin/env python3
"""Author low-frequency mansion surfaces on the native 320px grid.
Tile IDs match the 640 comparison map; 2x2 blocks encode one display pixel.
"""
import importlib.util,json,sys
from pathlib import Path
HERE=Path(__file__).resolve().parent
v2='--v2' in sys.argv
args=sys.argv[:];sys.argv=[sys.argv[0]]
spec=importlib.util.spec_from_file_location('composition',HERE/'generate_composition_assets.py')
a=importlib.util.module_from_spec(spec);spec.loader.exec_module(a);sys.argv=args
n,Canvas=a.n,a.Canvas;n.FORCE=True
out=Path(__file__).resolve().parents[2]/'assets/exploration'/('furniture_art320_v2' if v2 else 'furniture_art320');out.mkdir(parents=True,exist_ok=True)
tiles=Canvas(256,256)
def r(i,x,y,w,h,c):tiles.r((i%8)*32+x*2,(i//8)*32+y*2,w*2,h*2,c)
for i in range(64):
 if i in (0,1):
  r(i,0,0,16,16,2)
  # Each board uses a single soft bevel; staggered joins repeat cleanly.
  for y in (0,8):
   r(i,0,y,16,1,1);r(i,0,y+1,16,1,3)
   if (y//8+i)%2:r(i,8,y+1,1,7,1)
   else:r(i,0,y+1,1,7,1)
 elif i in (2,3,4,5,6):
  r(i,0,0,16,16,1 if i!=3 else 11)
  if i==3:
   for x in (0,8):
    r(i,x+1,2,6,9,10);r(i,x+2,3,4,7,12);r(i,x+2,4,4,5,11)
  else:
   r(i,2,2,2,10,3);r(i,12,2,2,10,3)
  for y,c in ((0,0),(1,4),(12,0),(13,4),(15,0)):r(i,0,y,16,1,c)
  if i in (4,5):
   r(i,1,0,1,16,4);r(i,14,0,1,16,4)
 elif 16<=i<=24:
  row,col=divmod(i-16,3);r(i,0,0,16,16,10)
  # Four subdued spaced diamonds per tile rather than a high-frequency weave.
  if not v2:
   for x,y in ((4,4),(12,4),(4,12),(12,12)):
    r(i,x,y-1,1,1,11);r(i,x-1,y,3,1,12);r(i,x,y+1,1,1,11)
  if row==0:r(i,0,0,16,1,13);r(i,0,2,16,1,3)
  if row==2:r(i,0,15,16,1,13);r(i,0,13,16,1,3)
  if col==0:r(i,0,0,1,16,13);r(i,2,0,1,16,3)
  if col==2:r(i,15,0,1,16,13);r(i,13,0,1,16,3)
  if v2 and row in (0,2) and col in (0,2):
   x=4 if col==0 else 11;y=4 if row==0 else 11
   r(i,x,y,2,1,12);r(i,x,y+1,1,1,12)
n.png(out/'tiles.png',256,256,tiles.p)
(out/'tiles.tsj').write_text(json.dumps(dict(type='tileset',version='1.10',name='mansion_320_surfaces',tilewidth=32,tileheight=32,tilecount=64,columns=8,image='tiles.png',imagewidth=256,imageheight=256,margin=0,spacing=0),indent=2)+'\n')
print('Drew 320-grid surface tiles')
