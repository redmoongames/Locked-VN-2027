#!/usr/bin/env python3
"""Second 320px iteration, based on the in-engine room screenshot reference."""
import json,math,struct,subprocess
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'assets/exploration';D=R/'furniture_art320_v2'
f=D/'entry.png';w,h=struct.unpack('>II',f.read_bytes()[16:24]);cols=w//32;rows=h//32
spec={'type':'tileset','version':'1.10','name':'furniture_320_v2_entry','tilewidth':32,'tileheight':32,'tilecount':cols*rows,'columns':cols,'image':'entry.png','imagewidth':w,'imageheight':h,'margin':0,'spacing':0,'properties':[{'name':'palette_map','type':'string','value':'palettes/furniture_art640.json'}]}
(D/'entry.tsj').write_text(json.dumps(spec,indent=2)+'\n')
raw=subprocess.run(['ffmpeg','-v','error','-i',str(f),'-f','rawvideo','-pix_fmt','rgba','-'],capture_output=True,check=True).stdout
rects=[]
for row in range(2):
 for col in range(3):
  x0=col*w//3;x1=(col+1)*w//3;y0=row*h//2;y1=(row+1)*h//2
  xs=[];ys=[]
  for y in range(y0,y1):
   for x in range(x0,x1):
    if raw[(y*w+x)*4+3]>=128:xs.append(x);ys.append(y)
  if not xs:raise ValueError('empty sprite cell')
  rects.append((min(xs),min(ys),max(xs)+1,max(ys)+1,x0,y0,x1,y1))
m=json.loads((R/'rooms/mansion_compare_640_pixel320.tmj').read_text());layers={x['name']:x for x in m['layers']}
for ts in m['tilesets']:
 if ts['firstgid']==1:ts['source']='../furniture_art320_v2/tiles.tsj'
m['tilesets'].append({'firstgid':5000,'source':'../furniture_art320_v2/entry.tsj'})
assign={'entry_sofa':0,'entry_chair':1,'entry_console':2,'entry_clock':3,'entry_window_left':4,'entry_window_right':4,'entry_mirror':5}
collisions={o['name']:o for o in layers['collision']['objects']}
for o in layers['props_depth']['objects']:
 if o['name'] not in assign:continue
 bx,by,ex,ey,x0,y0,x1,y1=rects[assign[o['name']]]
 ow=max(2*math.ceil(o['width']/2),2*math.ceil((ex-bx)/8));oh=max(2*math.ceil(o['height']/2),2*math.ceil((ey-by)/8))
 sw,sh=ow*4,oh*4
 if sw>x1-x0 or sh>y1-y0:raise ValueError(f'object {o["name"]} exceeds atlas cell')
 sx=(max(x0,min(x1-sw,round((bx+ex-sw)/2)))//4)*4;sy=(max(y0,min(y1-sh,round((by+ey-sh)/2)))//4)*4
 center=o['x']+o['width']/2;bottom=o['y']+o['height'];move=48 if o['name'] in ('entry_sofa','entry_chair') else 0
 o.update(x=round(center-ow/2),y=max(0,round(bottom-oh))+move,width=ow,height=oh,type='atlas_sprite')
 vals={'tileset_firstgid':5000,'source_x':sx,'source_y':sy,'source_width':sw,'source_height':sh}
 o['properties']=[{'name':k,'type':'int','value':v} for k,v in vals.items()]
 c=collisions.get(o['name']+' base')
 if c:c.update(x=o['x']+4,y=o['y']+oh-8,width=ow-8,height=8)
(R/'rooms/mansion_compare_640_pixel320_v2.tmj').write_text(json.dumps(m,ensure_ascii=False,indent=2)+'\n')
print('Built second iteration: calm carpet and seven entry furniture placements')
