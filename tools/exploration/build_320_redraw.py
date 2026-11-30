#!/usr/bin/env python3
"""Build a low-detail variant of the 640 map on the 320 output grid.
The generated atlas PNGs are not modified; ffmpeg is only used to measure alpha.
"""
import json, math, struct, subprocess
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'assets/exploration';D=R/'furniture_art320'
firsts={'entry':169,'kitchen':1800,'bedroom':3400}
rects={};image_sizes={}
for name in ('entry','kitchen','bedroom'):
 image=D/(name+'.png');b=image.read_bytes();w,h=struct.unpack('>II',b[16:24]);image_sizes[name]=(w,h)
 cols,rows=w//32,h//32
 ts={'type':'tileset','version':'1.10','name':'furniture_320_'+name,'tilewidth':32,'tileheight':32,'tilecount':cols*rows,'columns':cols,'image':name+'.png','imagewidth':w,'imageheight':h,'margin':0,'spacing':0,'properties':[{'name':'palette_map','type':'string','value':'palettes/furniture_art640.json'}]}
 (D/(name+'.tsj')).write_text(json.dumps(ts,indent=2)+'\n')
 raw=subprocess.run(['ffmpeg','-v','error','-i',str(image),'-f','rawvideo','-pix_fmt','rgba','-'],capture_output=True,check=True).stdout
 for row in range(2):
  for col in range(3):
   x0=col*w//3;x1=(col+1)*w//3;y0=row*h//2;y1=(row+1)*h//2
   # Ignore bleed from the bottoms of top-row objects in the bedroom atlas.
   scan_y=y0+(24 if name=='bedroom' and row==1 else 0)
   xmin,ymin,xmax,ymax=x1,y1,-1,-1
   for y in range(scan_y,y1):
    for x in range(x0,x1):
     if raw[(y*w+x)*4+3]>=128:
      xmin=min(xmin,x);xmax=max(xmax,x);ymin=min(ymin,y);ymax=max(ymax,y)
   if xmax<0:raise ValueError(f'empty {name} {row},{col}')
   rects[name,row*3+col]=(xmin,ymin,xmax+1,ymax+1,x0,scan_y,x1,y1)

assign={
 'entry_sofa':('entry',0),'hall_sofa':('entry',0),'entry_chair':('entry',1),'entry_console':('entry',2),'entry_clock':('entry',3),'hall_bookcase':('entry',4),'bedroom_bookcase':('entry',4),'entry_coat':('entry',5),
 'kitchen_counter':('kitchen',0),'kitchen_oven':('kitchen',1),'kitchen_sink':('kitchen',2),'kitchen_table':('kitchen',3),'kitchen_chair_left':('kitchen',4),'kitchen_chair_right':('kitchen',4),'bedroom_chair':('kitchen',4),
 'bedroom_double':('bedroom',0),'bedroom_single':('bedroom',1),'bedroom_wardrobe':('bedroom',2),'bedroom_table':('bedroom',3),'bedroom_lamp':('bedroom',4),'entry_mirror':('bedroom',5)}
m=json.loads((R/'rooms/mansion_compare_640_art.tmj').read_text());layers={l['name']:l for l in m['layers']}
for t in m['tilesets']:
 if t['firstgid']==1:t['source']='../furniture_art320/tiles.tsj'
 for name,first in firsts.items():
  if t['firstgid']==first:t['source']=f'../furniture_art320/{name}.tsj'
for obj in layers['props_depth']['objects']:
 if obj['name'] not in assign:continue
 name,cell=assign[obj['name']];bx,by,ex,ey,x0,y0,x1,y1=rects[name,cell]
 # Width and height are even world pixels: one target pixel equals 2 world pixels.
 # Fit the whole silhouette and retain the original centre and foot anchor.
 ow=max(2*math.ceil(obj['width']/2),2*math.ceil((ex-bx)/8));oh=max(2*math.ceil(obj['height']/2),2*math.ceil((ey-by)/8))
 sw,sh=ow*4,oh*4
 if sw>x1-x0 or sh>y1-y0:raise ValueError(f'cell too small for {obj["name"]}: {sw}x{sh}')
 sx=max(x0,min(x1-sw,round(((bx+ex)-sw)/2)));sy=max(y0,min(y1-sh,round(((by+ey)-sh)/2)))
 # Source-coordinate divisibility by 4 makes the sampling predictable.
 sx=(sx//4)*4;sy=(sy//4)*4
 iw,ih=image_sizes[name]
 if sx<0 or sy<0 or sx+sw>iw or sy+sh>ih:raise ValueError('source rectangle outside image')
 cx=obj['x']+obj['width']/2;bottom=obj['y']+obj['height']
 obj.update(x=round(cx-ow/2),y=max(0,round(bottom-oh)),width=ow,height=oh)
 props={p['name']:p for p in obj['properties']}
 for key,val in {'source_x':sx,'source_y':sy,'source_width':sw,'source_height':sh}.items():props[key]['value']=val
(R/'rooms/mansion_compare_640_pixel320.tmj').write_text(json.dumps(m,ensure_ascii=False,indent=2)+'\n')
print(f'Redesigned surfaces and {len(assign)} furniture instances for 320')
