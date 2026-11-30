#!/usr/bin/env python3
"""Deterministic editable night-style pixel assets. Never touches maps or legacy art."""
import struct, sys, zlib, json
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'assets/exploration'
FORCE='--force' in sys.argv
HEX=['0b1020','111a2e','1a2941','233752','2d4666','385778','527395','7497b4','9bb9c9','c4d2d4','18142a','28213b','382c4d','524262','806b83','25191c','492922','733b27','a45a32','db8b48','f0b878','f1ccab','10121e','20283b','344765','576888','9fabb7','e5d8c0','9c6a45','dfad60','fbdf98']
C=[tuple(bytes.fromhex(s))+(255,) for s in HEX]; T=(0,0,0,0)
def save(p,data):
 p.parent.mkdir(parents=True,exist_ok=True)
 if p.exists() and not FORCE: return
 p.write_bytes(data)
def png(p,w,h,pixels):
 def chunk(t,d):return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
 raw=b''.join(b'\0'+b''.join(bytes(pixels[y*w+x]) for x in range(w)) for y in range(h))
 save(p,b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b''))
def rect(p,w,x,y,a,b,c):
 for yy in range(max(0,y),min(len(p)//w,y+b)):
  for xx in range(max(0,x),min(w,x+a)):p[yy*w+xx]=C[c]
def line(p,w,x,y,a,b,c):
 # grid aligned rectangles
 rect(p,w,x,y,a,b,c)
def tile(p,i,x,y,a,b,c): rect(p,256,(i%8)*32+x,(i//8)*32+y,a,b,c)
p=[T]*(256*128)
# Flooring: broad boards with offset seams, low-contrast texture.
for i in range(4):
 tile(p,i,0,0,32,32,3 if i!=3 else 4)
 for y in range(0,32,8):
  tile(p,i,0,y,32,1,2);tile(p,i,(y//8%2)*16,y,1,8,2)
  tile(p,i,3+(y//8%2)*16,y+2,8,1,4)
# wall top, vertical wall and side trim
for i in (4,5,6):
 tile(p,i,0,0,32,32,[1,2,1][i-4]);tile(p,i,0,2,32,3,4);tile(p,i,0,26,32,3,5);tile(p,i,0,30,32,2,0)
 if i==5: tile(p,i,3,5,2,21,3);tile(p,i,28,5,2,21,3)
# carpet: center, top/side border, corner
for i in (7,8,9):
 tile(p,i,0,0,32,32,11);tile(p,i,0,0,32,2,13);tile(p,i,0,2,32,1,10)
 if i==9:tile(p,i,0,0,3,32,13)
# open/closed door
for i in (10,11):
 tile(p,i,0,0,32,32,0);tile(p,i,2,0,28,32,3);tile(p,i,5,3,22,29,1)
 if i==11:
  tile(p,i,7,5,18,26,4);tile(p,i,9,7,14,10,3);tile(p,i,9,19,14,10,3);tile(p,i,22,19,2,2,29)
 else: tile(p,i,5,27,22,5,6)
# window
for x,y,a,b,c in [(0,0,32,32,1),(3,2,26,27,4),(5,4,22,22,5),(7,5,18,18,7),(15,4,2,22,2),(5,14,22,2,2),(3,27,26,3,6)]:tile(p,12,x,y,a,b,c)
# console with legs, mirror, candle/ key (runtime pickup uses 16)
for x,y,a,b,c in [(2,12,28,5,2),(4,8,24,5,5),(6,13,20,9,3),(8,15,16,4,4),(5,22,3,8,2),(24,22,3,8,2),(13,16,5,1,7)]:tile(p,13,x,y,a,b,c)
for x,y,a,b,c in [(9,1,14,2,6),(6,3,20,24,5),(4,6,24,18,5),(7,5,18,20,7),(9,5,14,19,6),(11,6,3,14,8),(9,26,14,2,4)]:tile(p,14,x,y,a,b,c)
for x,y,a,b,c in [(13,23,8,3,5),(15,13,4,10,9),(14,12,6,2,6),(16,8,2,4,30),(15,10,4,2,29)]:tile(p,15,x,y,a,b,c)
# extra tiles: empty rug center (17), rug edges (18,19), staircase (20..23), coat rack (24), dark opening (25)
tile(p,16,0,0,32,32,11)
for i in (17,18):
 tile(p,i,0,0,32,32,11);tile(p,i,0,0,32,3,13);tile(p,i,0,4,32,1,12)
 if i==18:tile(p,i,0,0,4,32,13)
for i in range(19,23):
 tile(p,i,0,0,32,32,2);tile(p,i,3,0,26,32,12)
 for y in range(0,32,8): tile(p,i,3,y,26,2,14);tile(p,i,3,y+2,26,2,10)
 tile(p,i,1,0,3,32,6);tile(p,i,28,0,3,32,6)
for x,y,a,b,c in [(14,2,4,27,6),(8,5,16,2,7),(5,6,3,5,6),(24,6,3,5,6),(13,26,6,3,5),(8,29,16,2,4),(6,10,6,15,3),(7,11,4,13,5)]:tile(p,23,x,y,a,b,c)
tile(p,24,0,0,32,32,2);tile(p,24,4,7,24,25,0);tile(p,24,6,4,20,4,3);tile(p,24,8,2,16,3,4)
# Small key with a hollow bow and two teeth.
for x,y,a,b,c in [(4,10,8,8,29),(6,12,4,4,0),(12,13,14,2,29),(21,15,2,4,29),(24,15,2,3,29)]:tile(p,25,x,y,a,b,c)
# Character sheets hand-authored at native resolution, 4 idle frames; pixel shapes via rectangles.
def actor(red):
 w,h=128,48;z=[T]*(w*h)
 def box(f,x,y,a,b,c):rect(z,w,f*32+x,y,a,b,c)
 for f in range(4):
  # subtle breathing and blink; feet fixed at y=47
  blink=f==2; breath=1 if f in (1,2) else 0
  hair=(18 if red else 2);shadow=(17 if red else 1);hi=(19 if red else 4)
  # boots and skirt/coat silhouette
  box(f,10,41,5,5,22);box(f,18,41,5,5,22);box(f,9,44,7,3,0);box(f,18,44,7,3,0)
  box(f,9,23-breath,15,18,22);box(f,8,30-breath,17,10,23);box(f,10,24-breath,13,14,24)
  if red: box(f,7,30,19,9,23);box(f,9,38,15,3,24)
  box(f,6,24-breath,4,12,23);box(f,23,24-breath,4,12,23);box(f,6,34-breath,3,3,21);box(f,24,34-breath,3,3,21)
  # hair behind head
  box(f,7,7,19,20,shadow);box(f,6,10,4,19,hair);box(f,23,10,4,19,hair)
  if red: box(f,6,21,4,9,shadow);box(f,23,21,4,9,hair)
  # head with shaded hair, eyes, collar
  box(f,10,9,13,14,21);box(f,9,13,2,6,20);box(f,22,13,2,6,20)
  box(f,8,6,17,6,hair);box(f,9,4,14,3,shadow);box(f,9,8,14,3,hi);box(f,8,10,7,3,hair);box(f,19,9,6,4,hair)
  box(f,11,15,3,1 if blink else 2,0);box(f,19,15,3,1 if blink else 2,0);box(f,14,20,4,1,28)
  box(f,11,23-breath,3,2,26);box(f,20,23-breath,3,2,26);box(f,15,25-breath,3,2,8)
 return z
png(R/'tilesets/mansion_night.png',256,128,p)
save(R/'tilesets/mansion_night.tsj',(json.dumps(dict(type='tileset',version='1.10',name='mansion_night',tilewidth=32,tileheight=32,tilecount=32,columns=8,image='mansion_night.png',imagewidth=256,imageheight=128,margin=0,spacing=0),indent=2)+'\n').encode())
png(R/'characters/redhead_idle.png',128,48,actor(True));png(R/'characters/max_night_idle.png',128,48,actor(False))
# Four rows of 3 frames, retaining the same pixel language as the NPC.
base=actor(False); walk=[T]*(96*192)
for direction in range(4):
 for frame in range(3):
  for yy in range(48):
   for xx in range(32): walk[(direction*48+yy)*96+frame*32+xx]=base[yy*128+frame*32+xx]
  bx=frame*32;by=direction*48
  if direction==1: # back: hair and coat replace facial details
   rect(walk,96,bx+9,by+10,15,13,2);rect(walk,96,bx+10,by+11,13,8,3)
   rect(walk,96,bx+12,by+23,10,4,23)
  if direction>=2: # profile, retaining a single eye
   rect(walk,96,bx+(18 if direction==2 else 11),by+15,3,2,21)
  if frame==1: rect(walk,96,bx+9,by+42,7,3,23)
  if frame==2: rect(walk,96,bx+18,by+42,7,3,23)
png(R/'characters/max_night_walk.png',96,192,walk)
save(R/'palettes/mansion_night.gpl',('GIMP Palette\nName: Mansion Night\nColumns: 8\n#\n'+''.join('%d %d %d\t%s\n'%(*c[:3],HEX[i]) for i,c in enumerate(C))).encode())
print('Night assets generated (existing files preserved unless --force).')
