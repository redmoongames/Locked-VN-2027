#!/usr/bin/env python3
"""Generate replaceable prototype assets; existing files are preserved unless --force."""
import json, struct, zlib, sys
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'assets/exploration'; FORCE='--force' in sys.argv
P=['0d0b0c','1b1414','2a1f1b','3a2a22','4a3527','6b4a33','7a6a58','948471','b8a894','d8c7ae','7a1f1f','a83232','e0423f','e0a457','9fb7c9','6f8ba0','3f5a52','2b3b3a','c9c2b4','8a8f7a','101820','1c2a30']
C=[tuple(bytes.fromhex(c))+(255,) for c in P]; T=(0,0,0,0)
def save(p,data):
 p.parent.mkdir(parents=True,exist_ok=True)
 if not p.exists() or FORCE: p.write_bytes(data)
def js(p,data): save(p,(json.dumps(data,ensure_ascii=False,indent=2)+'\n').encode())
def png(p,w,h,pix):
 def chunk(t,d): return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
 raw=b''.join(b'\0'+bytes(sum((list(pix[y*w+x]) for x in range(w)),[])) for y in range(h))
 save(p,b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b''))
def rect(p,w,x,y,a,b,c):
 h=len(p)//w
 for yy in range(max(0,y),min(h,y+b)):
  for xx in range(max(0,x),min(w,x+a)): p[yy*w+xx]=C[c]
# 16 tiles, each immediately usable in Tiled
w=256; h=64; pix=[T]*(w*h)
for i in range(16):
 x=i%8*32; y=i//8*32
 if i in (0,1,2,3):
  rect(pix,w,x,y,32,32,[4,5,3,6][i])
  for yy in range(0,32,8):
   rect(pix,w,x,y+yy,32,1,3); rect(pix,w,x+((yy//8%2)*16),y+yy,1,8,3)
 elif i in (4,5,6):
  rect(pix,w,x,y,32,32,[2,3,4][i-4]); rect(pix,w,x,y+26,32,4,7)
 elif i in (7,8,9):
  rect(pix,w,x,y,32,32,10); rect(pix,w,x+2,y+2,28,28,11); rect(pix,w,x+5,y+5,22,22,10)
 elif i==10:
  rect(pix,w,x,y,32,32,3); rect(pix,w,x,y+24,32,8,7)
 elif i==11:
  rect(pix,w,x,y,32,32,1); rect(pix,w,x+3,y+2,26,28,5); rect(pix,w,x+7,y+5,18,22,3); rect(pix,w,x+23,y+16,2,2,13)
 elif i==12:
  rect(pix,w,x,y,32,32,1); rect(pix,w,x+4,y+3,24,23,15); rect(pix,w,x+15,y+3,2,23,8); rect(pix,w,x+4,y+14,24,2,8)
 elif i==13:
  rect(pix,w,x+3,y+2,26,29,3); rect(pix,w,x+5,y+4,22,20,5); rect(pix,w,x+6,y+25,20,5,1)
 elif i==14:
  rect(pix,w,x+3,y+2,26,29,7); rect(pix,w,x+7,y+5,18,22,15); rect(pix,w,x+12,y+8,3,14,14)
 else:
  rect(pix,w,x+4,y+4,24,24,4); rect(pix,w,x+7,y+7,18,18,13); rect(pix,w,x+14,y+3,4,8,9)
png(R/'tilesets/mansion_base.png',w,h,pix)
js(R/'tilesets/mansion_base.tsj',dict(type='tileset',version='1.10',name='mansion_base',tilewidth=32,tileheight=32,tilecount=16,columns=8,image='mansion_base.png',imagewidth=w,imageheight=h,margin=0,spacing=0))
# Character: four directions, three frames, 32x48
w=96;h=192;pix=[T]*(w*h)
for d in range(4):
 for f in range(3):
  x=f*32;y=d*48
  rect(pix,w,x+10,y+4,12,13,8);rect(pix,w,x+9,y+3,14,5,2)
  rect(pix,w,x+8,y+17,16,17,17);rect(pix,w,x+6,y+19,3,13,8);rect(pix,w,x+23,y+19,3,13,8)
  rect(pix,w,x+9+(f==1)*2,y+34,6,12,2);rect(pix,w,x+17-(f==2)*2,y+34,6,12,2)
  if d==0: rect(pix,w,x+12,y+11,2,2,1);rect(pix,w,x+19,y+11,2,2,1)
  if d==1: rect(pix,w,x+10,y+8,12,8,2)
  if d>=2: rect(pix,w,x+(10 if d==2 else 20),y+11,2,2,1)
png(R/'characters/max_placeholder.png',w,h,pix)
save(R/'palettes/mansion.gpl',('GIMP Palette\nName: Mansion\nColumns: 8\n#\n'+''.join('%d %d %d\t%s\n'%(*c[:3],P[i]) for i,c in enumerate(C))).encode())
def prop(k,v): return {'name':k,'type':('bool' if isinstance(v,bool) else 'float' if isinstance(v,float) else 'int' if isinstance(v,int) else 'string'),'value':v}
def obj(id,name,x,y,w=0,h=0,typ='',**kw): return dict(id=id,name=name,type=typ,x=x,y=y,width=w,height=h,rotation=0,visible=True,properties=[prop(k,v) for k,v in kw.items()])
def make(room,W,H):
 layers=[]; lid=0
 def tile(name,data):
  nonlocal lid;lid+=1;layers.append(dict(id=lid,name=name,type='tilelayer',width=W,height=H,x=0,y=0,visible=True,opacity=1,data=data))
 def objects(name,arr):
  nonlocal lid;lid+=1;layers.append(dict(id=lid,name=name,type='objectgroup',x=0,y=0,visible=True,opacity=1,objects=arr,draworder='topdown'))
 floor=[1]*(W*H);walls=[0]*(W*H)
 for y in range(H):
  for x in range(W):
   if y<2: walls[y*W+x]=5 if y==0 else 6
   if x==0 or x==W-1 or y==H-1: walls[y*W+x]=7
 for y in range(5,min(H-2,10)):
  for x in range(5,min(W-3,13)): floor[y*W+x]=8
 tile('floor',floor);tile('walls',walls)
 back=[0]*(W*H)
 back[1*W+5]=13
 if room=='mansion_entery':
  back[(H-2)*W+9]=12; back[(H-2)*W+10]=12
 else:
  back[2*W+12]=12; back[2*W+13]=12
 tile('props_back',back)
 # Tile objects have a bottom-left anchor as in Tiled.
 depth=[]
 for i,(x,y,gid) in enumerate(([(3,3,14),(8,3,15),(13,4,14),(15,5,16)] if room=='mansion_entery' else [(8,3,14),(15,3,15),(23,3,14)])):
  depth.append(dict(id=100+i,name='furniture',type='',x=x*32,y=(y+1)*32,width=32,height=32,rotation=0,visible=True,gid=gid))
 objects('props_depth',depth);tile('props_front',[0]*(W*H));tile('overhead',[0]*(W*H))
 col=[obj(200,'north',0,0,W*32,64),obj(201,'south',0,(H-1)*32,W*32,32),obj(202,'left',0,0,32,H*32),obj(203,'right',(W-1)*32,0,32,H*32)]
 for i,o in enumerate(depth): col.append(obj(210+i,'furniture base',o['x'],o['y']-8,32,8))
 objects('collision',col)
 if room=='mansion_entery':
  entities=[obj(300,'corridor door',W*32-88,5*32,24,64,'door',target_room='mansion_corridor',target_spawn='from_entry',state='closed',locked=False,interaction_distance=48),obj(301,'mirror',8*32,3*32,32,32,'inspect',message='A dim reflection watches Max.'),obj(302,'key',13*32,4*32,32,32,'pickup',message='You found a key.'),obj(303,'candle',15*32,5*32,32,32,'inspect',message='The candle flickers.'),obj(304,'front door',9*32,(H-2)*32,64,16,'inspect',message='The entrance is shut.')]
  sp=[obj(400,'start',10*32,11*32),obj(401,'from_corridor',(W-4)*32,7*32)]
 else:
  entities=[obj(300,'entry door',40,5*32,24,64,'door',target_room='mansion_entery',target_spawn='from_corridor',state='closed',locked=False,interaction_distance=48),obj(301,'locked door',12*32,64,64,20,'door',locked=True,message='The door is locked.')]
  sp=[obj(400,'from_entry',4*32,6*32),obj(401,'start',4*32,6*32)]
 objects('entities',entities);objects('triggers',[]);objects('spawns',sp)
 objects('lights',[obj(500,'window',5*32,3*32,0,0,'',color='#9fb7c9',radius=100,intensity=0.45,enabled=True),obj(501,'candle',15*32,5*32,0,0,'',color='#e0a457',radius=110,intensity=0.65,enabled=True)])
 js(R/'rooms'/f'{room}.tmj',dict(type='map',version='1.10',tiledversion='1.10.2',orientation='orthogonal',renderorder='right-down',width=W,height=H,tilewidth=32,tileheight=32,infinite=False,nextlayerid=lid+1,nextobjectid=600,layers=layers,tilesets=[dict(firstgid=1,source='../tilesets/mansion_base.tsj')]))
make('mansion_entery',20,14);make('mansion_corridor',32,10)
