#!/usr/bin/env python3
"""Place generated furniture atlases into a separate, editable 640 study.

PNG assets are untouched; alpha measurements select explicit native atlas rectangles.
The runtime uses integer 4:1 nearest sampling and a documented palette/alpha filter.
Requires ffmpeg only when regenerating rectangle metadata.
"""
import json, struct, subprocess
from pathlib import Path

R=Path(__file__).resolve().parents[2]/'assets/exploration'
D=R/'furniture_art640'
names=('entry','kitchen','bedroom')
firsts={'entry':169,'kitchen':1800,'bedroom':3400}
# Destination palette is the existing night palette, not baked into the image.
colors=[]
for line in (R/'palettes/mansion_480_art.gpl').read_text().splitlines():
    p=line.split()
    if len(p)>=3 and all(x.isdigit() for x in p[:3]):
        rgb=tuple(map(int,p[:3]));colors.append('#%02x%02x%02x'%rgb)
(R/'palettes/furniture_art640.json').write_text(json.dumps({'nearest_colors':colors,'alpha_threshold':128},indent=2)+'\n')
rectangles={}
for name in names:
    image=D/(name+'.png'); data=image.read_bytes()
    if data[:8]!=b'\x89PNG\r\n\x1a\n':raise ValueError(f'{image}: not PNG')
    w,h=struct.unpack('>II',data[16:24]); cols=w//32; rows=h//32
    ts={'type':'tileset','version':'1.10','name':'furniture_art640_'+name,'tilewidth':32,'tileheight':32,'tilecount':cols*rows,'columns':cols,'image':name+'.png','imagewidth':w,'imageheight':h,'margin':0,'spacing':0,'properties':[{'name':'palette_map','type':'string','value':'palettes/furniture_art640.json'}]}
    (D/(name+'.tsj')).write_text(json.dumps(ts,indent=2)+'\n')
    raw=subprocess.run(['ffmpeg','-v','error','-i',str(image),'-f','rawvideo','-pix_fmt','rgba','-'],capture_output=True,check=True).stdout
    if len(raw)!=w*h*4:raise ValueError('unexpected decoded PNG size')
    for row in range(2):
      for col in range(3):
        x0=col*w//3;x1=(col+1)*w//3;y0=row*h//2;y1=(row+1)*h//2
        xmin,ymin,xmax,ymax=x1,y1,-1,-1
        for y in range(y0,y1):
          for x in range(x0,x1):
            if raw[(y*w+x)*4+3]>=128:
              xmin=min(xmin,x);xmax=max(xmax,x);ymin=min(ymin,y);ymax=max(ymax,y)
        if xmax<0:raise ValueError(f'empty sheet cell {name} {row},{col}')
        # Expand to a multiple of four. All assets share the same exact 4:1 sampling.
        xmin=(xmin//4)*4;ymin=(ymin//4)*4;xmax=min(w,((xmax+4)//4)*4);ymax=min(h,((ymax+4)//4)*4)
        rectangles[name,row*3+col]=(xmin,ymin,xmax-xmin,ymax-ymin)

m=json.loads((R/'rooms/mansion_compare_640_refined.tmj').read_text())
layers={l['name']:l for l in m['layers']}
for name in names:m['tilesets'].append({'firstgid':firsts[name],'source':f'../furniture_art640/{name}.tsj'})
assign={
 'entry_sofa':('entry',0),'hall_sofa':('entry',0),'entry_chair':('entry',1),'entry_console':('entry',2),'entry_clock':('entry',3),'hall_bookcase':('entry',4),'bedroom_bookcase':('entry',4),'entry_coat':('entry',5),
 'kitchen_counter':('kitchen',0),'kitchen_oven':('kitchen',1),'kitchen_sink':('kitchen',2),'kitchen_table':('kitchen',3),'kitchen_chair_left':('kitchen',4),'kitchen_chair_right':('kitchen',4),'bedroom_chair':('kitchen',4),
 'bedroom_double':('bedroom',0),'bedroom_single':('bedroom',1),'bedroom_wardrobe':('bedroom',2),'bedroom_table':('bedroom',3),'bedroom_lamp':('bedroom',4),'entry_mirror':('bedroom',5)}
collisions={o['name']:o for o in layers['collision']['objects']}
for obj in layers['props_depth']['objects']:
    if obj['name'] not in assign:continue
    name,cell=assign[obj['name']];sx,sy,sw,sh=rectangles[name,cell]
    width,height=sw//4,sh//4
    cx=obj['x']+obj['width']/2; bottom=obj['y']+obj['height']
    obj.update(x=round(cx-width/2),y=max(0,round(bottom-height)),width=width,height=height,type='atlas_sprite')
    values={'tileset_firstgid':firsts[name],'source_x':sx,'source_y':sy,'source_width':sw,'source_height':sh}
    obj['properties']=[{'name':key,'type':'int','value':value} for key,value in values.items()]
    base=collisions.get(obj['name']+' base')
    if base:base.update(x=obj['x']+4,y=obj['y']+height-8,width=max(1,width-8),height=8)
(R/'rooms/mansion_compare_640_art.tmj').write_text(json.dumps(m,ensure_ascii=False,indent=2)+'\n')
(D/'rectangles.json').write_text(json.dumps({f'{k[0]}_{k[1]}':v for k,v in rectangles.items()},indent=2)+'\n')
print(f'Placed {len(assign)} atlas-backed objects from three sheets')
