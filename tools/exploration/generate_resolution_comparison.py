#!/usr/bin/env python3
"""Three comparable native-resolution art tiers from one object/layout manifest."""
import importlib.util,json,sys
from pathlib import Path
args=sys.argv[:];force='--force' in args;sys.argv=[sys.argv[0]]
spec=importlib.util.spec_from_file_location('art',Path(__file__).with_name('generate_480_art.py'));art=importlib.util.module_from_spec(spec);spec.loader.exec_module(art);sys.argv=args
n=art.n;n.FORCE=force;Canvas=art.Canvas;R=n.R;T=n.T
INK,DARK,WALL,WALL2,MOULD,BLUE1,BLUE2,ICE=art.INK,art.DARK,art.WALL,art.WALL2,art.MOULD,art.BLUE1,art.BLUE2,art.ICE
WOOD0,WOOD1,WOOD2,WOOD3,WOOD4,CREAM=art.WOOD0,art.WOOD1,art.WOOD2,art.WOOD3,art.WOOD4,art.CREAM
LEAF0,LEAF1,LEAF2,LEAF3=art.LEAF0,art.LEAF1,art.LEAF2,art.LEAF3
SKIN0,SKIN1,SKIN2,HAIR0,HAIR1,HAIR2=art.SKIN0,art.SKIN1,art.SKIN2,art.HAIR0,art.HAIR1,art.HAIR2
# Rectangles are authored in logical 16px units and rasterized at each tier's native scale.
class Draw:
 def __init__(self,w,h,unit):self.unit=unit;self.c=Canvas(round(w*unit),round(h*unit))
 def rect(self,x,y,w,h,col):
  x0=round(x*self.unit);y0=round(y*self.unit);x1=round((x+w)*self.unit);y1=round((y+h)*self.unit)
  self.c.r(x0,y0,max(0,x1-x0),max(0,y1-y0),col)
 def poly(self,pts,col):self.c.poly([(round(x*self.unit),round(y*self.unit)) for x,y in pts],col)
 def oval(self,cx,cy,rx,ry,col):self.c.oval(round(cx*self.unit),round(cy*self.unit),max(1,round(rx*self.unit)),max(1,round(ry*self.unit)),col)
 def save(self,path):n.png(path,self.c.w,self.c.h,self.c.p)
# Identical placements and logical sprite extents across all variants.
objects=[
 ('kitchen_counter','counter',48,48,48,24,True),('kitchen_oven','oven',144,48,24,32,True),('kitchen_sink','sink',208,48,32,24,True),('kitchen_table','table',80,240,40,24,True),('kitchen_chair_left','chair',56,240,16,16,True),('kitchen_chair_right','chair',132,240,16,16,True),('kitchen_pot','pot',240,240,8,8,False),
 ('entry_door','door',560,272,32,32,False),('entry_window_left','window',432,0,24,32,False),('entry_window_right','window',672,0,24,32,False),('entry_clock','clock',480,0,16,32,False),('entry_mirror','mirror',544,0,16,24,False),('entry_console','console',608,48,48,32,True),('entry_coat','coat',400,48,16,32,True),('entry_sofa','sofa',432,240,24,16,True),('entry_chair','chair',496,240,16,16,True),('entry_pot','pot',704,240,8,8,False),
 ('hall_window_left','window',816,0,24,32,False),('hall_window_right','window',960,0,24,32,False),('hall_bookcase','bookcase',880,0,16,24,False),('hall_column_left','column',832,48,16,32,True),('hall_column_right','column',1040,48,16,32,True),('hall_sofa','sofa',832,240,24,16,True),('hall_portrait','portrait',1088,0,16,24,False),
 ('bedroom_double','doublebed',1184,48,24,32,True),('bedroom_single','singlebed',1248,48,16,32,True),('bedroom_bookcase','bookcase',1328,48,16,24,True),('bedroom_wardrobe','wardrobe',1392,48,24,32,True),('bedroom_chair','chair',1200,240,16,16,True),('bedroom_table','sidetable',1248,240,16,16,True),('bedroom_lamp','lamp',1328,240,8,24,True)]
# Pixel Lands atlas entries at high tier; all source rectangles match the exact native object size.
atlas={'chair':(128,0,32,32,65),'sofa':(0,128,48,32,65),'bookcase':(160,128,32,48,65),'doublebed':(176,32,48,64,65),'singlebed':(224,32,32,64,65),'pot':(0,0,16,16,105)}
types={typ:(w,h) for _,typ,x,y,w,h,solid in objects}
def draw_prop(typ,w,h,unit,detail):
 d=Draw(w,h,unit);r=d.rect
 # Bold silhouette and controlled material ramps.
 if typ in ('chair','sofa'):
  r(1,2,w-2,h-4,INK);r(2,2,w-4,h*.58,WALL2);r(3,3,w-6,h*.42,MOULD);r(2,h*.58,w-4,h*.24,BLUE1);r(2,h-2,3,2,WOOD1);r(w-5,h-2,3,2,WOOD1)
  if detail>=1:r(4,h*.58,w-8,1,BLUE2);r(w/2-0.5,4,1,max(1,h*.35),WALL)
  if detail>=2:
   for x in range(5,w-4,4):r(x,6,1,1,WALL)
 elif typ in ('bookcase','wardrobe'):
  r(0,0,w,h,INK);r(1,1,w-2,h-2,WOOD2);r(2,2,w-4,h-4,WOOD0)
  if typ=='bookcase':
   for y in range(5,h-3,6):
    r(2,y,w-4,1,WOOD4)
    for x in range(3,w-3,3):r(x,y-3,1,3,[BLUE2,WOOD3,LEAF2][(x+y)%3])
  else:r(w/2-0.5,3,1,h-7,INK);r(w/2+1,h/2,1,2,29)
  if detail>=1:r(1,1,w-2,1,WOOD4);r(1,h-3,w-2,1,WOOD3)
 elif typ in ('doublebed','singlebed'):
  r(0,0,w,h,INK);r(1,1,w-2,h-2,WOOD2);r(2,3,w-4,h-6,BLUE1);r(3,4,w-6,6,CREAM);r(2,12,w-4,h-16,WALL2)
  if detail>=1:r(3,13,w-6,1,BLUE2);r(3,h-6,w-6,1,BLUE1)
  if detail>=2:
   for x in range(4,w-4,4):r(x,15,1,max(1,h-22),MOULD)
 elif typ in ('counter','console','sink','table','sidetable'):
  r(0,5,w,h-7,INK);r(1,4,w-2,3,WOOD3);r(2,4,w-4,1,WOOD4);r(2,8,w-4,max(2,h-14),WOOD1)
  for x in (3,w-5):r(x,h-7,2,6,WOOD3)
  if typ=='sink':r(w/2-5,4,10,3,BLUE2);r(w/2-3,3,6,1,ICE)
  if detail>=1:r(3,9,w-6,1,WOOD2);r(w/2-1,11,2,1,29)
  if detail>=2:
   for x in range(5,w-4,7):r(x,5,2,1,WOOD4)
 elif typ=='oven':
  r(0,1,w,h-2,INK);r(2,2,w-4,h-5,BLUE1);r(4,6,w-8,h-13,DARK);r(6,h-12,w-12,6,WOOD2);r(8,h-11,w-16,4,29)
  if detail>=1:r(4,3,w-8,1,BLUE2)
 elif typ=='window':
  r(0,0,w,h,INK);r(2,2,w-4,h-4,WOOD3);r(4,4,w-8,h-8,BLUE1);r(w/2-1,4,2,h-8,INK);r(4,h/2-1,w-8,2,INK)
  if detail>=1:r(5,5,3,3,ICE);r(2,h-4,w-4,1,BLUE2)
 elif typ in ('clock','mirror','portrait'):
  r(1,0,w-2,h,INK);r(2,1,w-4,h-2,WOOD2)
  if typ=='clock':d.oval(w/2,8,5,5,CREAM);r(w/2,5,1,4,INK);r(w/2-2,8,3,1,INK);r(5,16,w-10,h-20,BLUE1)
  elif typ=='mirror':d.oval(w/2,h/2,w/2-3,h/2-3,BLUE1);r(w/2-2,5,1,h-10,ICE)
  else:r(3,3,w-6,h-6,WALL);d.oval(w/2,h/2,3,4,BLUE2)
  if detail>=1:r(3,2,w-6,1,WOOD4)
 elif typ=='door':
  r(0,0,w,h,INK);r(1,1,w-2,h-2,BLUE1);r(3,3,w-6,h-5,WOOD1);r(w/2-1,3,2,h-5,INK);r(w/2-3,h/2,1,2,29);r(w/2+2,h/2,1,2,29)
  if detail>=1:
   for x in (5,w/2+3):r(x,6,w/2-9,6,WOOD2);r(x,16,w/2-9,8,WOOD0)
 elif typ=='coat':
  r(w/2-1,2,2,h-4,WOOD3);r(2,8,w-4,2,WOOD2);r(w/2-4,h-3,8,2,WOOD3);r(w/2+1,9,4,12,BLUE1)
 elif typ=='column':
  r(0,1,w,4,INK);r(2,0,w-4,4,BLUE1);r(3,5,w-6,h-10,BLUE1);r(5,6,2,h-12,BLUE2);r(1,h-5,w-2,4,MOULD)
 elif typ=='pot':
  r(2,5,4,3,WOOD2);r(1,2,6,3,LEAF1);r(2,1,1,3,LEAF2);r(5,1,1,3,LEAF3)
 elif typ=='lamp':
  r(2,1,w-4,5,CREAM);r(1,5,w-2,2,WOOD3);r(w/2-1,7,2,h-10,WOOD3);r(1,h-3,w-2,2,WOOD2)
 return d
# Character frames share a logical 24x48 canvas; 48Free supplies high-tier 48x96.
def character(unit,red,direction,frame):
 d=Draw(24,48,unit);r=d.rect;hair=HAIR1 if red else WALL2;dark=HAIR0 if red else INK;shine=HAIR2 if red else BLUE1;bob=1 if red and frame==1 else 0
 for x,lift in ((7,frame==1 and not red),(14,frame==2 and not red)):
  r(x,36-int(lift),4,9,INK);r(x-1,44,6,3,INK);r(x,44,4,1,WOOD2)
 d.poly([(7,20-bob),(17,20-bob),(20,23-bob),(19,35),(20,39),(4,39),(5,35),(4,23-bob)],INK)
 d.poly([(7,22-bob),(17,22-bob),(18,26-bob),(18,34),(19,38),(5,38),(6,34),(6,26-bob)],WALL2);r(7,25-bob,10,10,WALL);r(5,33-bob,2,3,SKIN1);r(17,33-bob,2,3,SKIN1)
 if red:r(6,37,12,1,BLUE1);r(7,39,10,1,CREAM)
 else:r(11,25,2,10,INK);r(9,26,1,6,BLUE2)
 d.poly([(6,5),(8,2),(11,1),(15,1),(19,5),(20,11),(19,20),(17,24),(7,24),(4,20),(4,10)],dark)
 d.poly([(6,6),(8,3),(11,2),(15,2),(18,6),(19,11),(18,19),(16,22),(7,22),(5,19),(5,10)],hair)
 if red:r(4,12,3,16,dark);r(17,12,3,16,dark);r(5,14,1,10,shine);r(18,14,1,10,hair)
 if direction==1:r(7,9,10,12,hair);r(8,7,7,2,shine)
 else:
  r(7,10,10,11,SKIN1);r(8,12,8,4,SKIN2);r(8,19,8,1,SKIN0);r(6,8,12,4,hair);r(7,6,8,2,shine)
  blink=red and frame==2;r(8,14,2,1 if blink else 2,INK);r(14,14,2,1 if blink else 2,INK)
  if direction==2:r(14,14,2,2,SKIN2)
  if direction==3:r(8,14,2,2,SKIN2)
 r(8,22-bob,2,2,CREAM);r(14,22-bob,2,2,CREAM)
 return d.c
def prop(k,v):return dict(name=k,type='bool' if isinstance(v,bool) else 'float' if isinstance(v,float) else 'int' if isinstance(v,int) else 'string',value=v)
def obj(i,name,x,y,w=0,h=0,typ='',**kw):return dict(id=i,name=name,type=typ,x=x,y=y,width=w,height=h,rotation=0,visible=True,properties=[prop(k,v) for k,v in kw.items()])
for tier,tile in ((320,16),(480,24),(640,32)):
 unit=tile/16;folder=R/'comparison'/str(tier);folder.mkdir(parents=True,exist_ok=True)
 # Independent tile artwork, with extra strokes only within existing tiles at higher detail.
 atlasimg=Canvas(tile*8,tile*8)
 def tr(i,x,y,w,h,col):
  x0=round(x*unit);y0=round(y*unit);x1=round((x+w)*unit);y1=round((y+h)*unit)
  atlasimg.c if False else None
  atlasimg.r((i%8)*tile+x0,(i//8)*tile+y0,max(0,x1-x0),max(0,y1-y0),col)
 for i in range(64):
  if i in (0,1):
   tr(i,0,0,16,16,art.n.C.index(art.n.C[art.WALL2]) if False else 3)
   for yy in (0,8):tr(i,0,yy,16,1,2);tr(i,0 if (i+yy//8)%2==0 else 8,yy,1,8,2)
   if tier>=480:tr(i,3,4,3,0.7,4)
   if tier>=640:tr(i,10,12,3,0.5,4)
  elif i in (2,3,4,5,6):
   tr(i,0,0,16,16,INK if i in (2,4,5,6) else WALL)
   if i==2:tr(i,0,1,16,2,MOULD);tr(i,0,13,16,2,WOOD1)
   elif i==3:tr(i,0,12,16,2,WOOD2);tr(i,0,14,16,2,BLUE1)
   elif i in (4,5):tr(i,2 if i==4 else 12,0,2,16,BLUE1);tr(i,12 if i==4 else 2,0,2,16,MOULD)
   else:tr(i,0,0,16,2,BLUE1);tr(i,0,13,16,2,MOULD)
   if tier>=480 and i==3:
    for xx in (3,11):tr(i,xx,5,1,1,MOULD)
   if tier>=640 and i==3:
    for xx in (3,11):tr(i,xx-1,7,3,0.5,WALL2)
  elif 16<=i<=24:
   k=i-16;row=k//3;col=k%3;tr(i,0,0,16,16,WALL)
   if row==0:tr(i,0,0,16,2,WOOD3);tr(i,0,3,16,0.7,BLUE1)
   if row==2:tr(i,0,14,16,2,WOOD3);tr(i,0,12,16,0.7,BLUE1)
   if col==0:tr(i,0,0,2,16,WOOD3)
   if col==2:tr(i,14,0,2,16,WOOD3)
   if tier>=480:
    for yy in (5,11):
     for xx in (5,11):tr(i,xx,yy,0.7,0.7,WALL2)
   if tier>=640:tr(i,7,7,2,0.5,MOULD);tr(i,8,6,0.5,3,MOULD)
 n.png(folder/'tiles.png',tile*8,tile*8,atlasimg.p)
 ts=dict(type='tileset',version='1.10',name='comparison_'+str(tier),tilewidth=tile,tileheight=tile,tilecount=64,columns=8,image='tiles.png',imagewidth=tile*8,imageheight=tile*8,margin=0,spacing=0)
 n.save(folder/'tiles.tsj',(json.dumps(ts,indent=2)+'\n').encode())
 for typ,(w,h) in types.items():draw_prop(typ,w,h,unit,0 if tier==320 else 1 if tier==480 else 2).save(folder/(typ+'.png'))
 # Three-frame walk sprites for low/medium; high tier uses the supplied 48Free source.
 if tier!=640:
  fw=round(24*unit);fh=round(48*unit);walk=Canvas(fw*3,fh*4);idle=Canvas(fw*4,fh)
  for di in range(4):
   for f in range(3):
    c=character(unit,False,di,f)
    for yy in range(fh):walk.p[(di*fh+yy)*walk.w+f*fw:(di*fh+yy)*walk.w+(f+1)*fw]=c.p[yy*fw:(yy+1)*fw]
  for f in range(4):
   c=character(unit,True,0,f)
   for yy in range(fh):idle.p[yy*idle.w+f*fw:yy*idle.w+(f+1)*fw]=c.p[yy*fw:(yy+1)*fw]
  n.png(folder/'player_walk.png',walk.w,walk.h,walk.p);n.png(folder/'girl_idle.png',idle.w,idle.h,idle.p)
 W,H=96,20;layers=[]
 def tl(name,data):layers.append(dict(id=len(layers)+1,name=name,type='tilelayer',width=W,height=H,x=0,y=0,visible=True,opacity=1,data=data))
 def ol(name,data):layers.append(dict(id=len(layers)+1,name=name,type='objectgroup',x=0,y=0,visible=True,opacity=1,objects=data,draworder='topdown'))
 floor=[1+(x+y)%2 for y in range(H) for x in range(W)];walls=[0]*(W*H)
 for y in range(H):
  for x in range(W):
   if y==0:walls[y*W+x]=3
   elif y in (1,2):walls[y*W+x]=4
   if x==0 and y>2:walls[y*W+x]=5
   if x==W-1 and y>2:walls[y*W+x]=6
   if y==H-1:walls[y*W+x]=7
   if x in (24,48,72) and 3<=y<H-1 and not 8<=y<=13:walls[y*W+x]=5
 def rug(x0,y0,x1,y1):
  for y in range(y0,y1+1):
   for x in range(x0,x1+1):floor[y*W+x]=17+(0 if y==y0 else 2 if y==y1 else 1)*3+(0 if x==x0 else 2 if x==x1 else 1)
 for bounds in ((3,8,20,14),(27,8,44,14),(51,9,69,13),(75,8,93,14)):rug(*bounds)
 tl('floor',floor);tl('walls',walls);tl('props_back',[0]*(W*H));visual=[];coll=[]
 for i,(name,typ,x,y,w,h,solid) in enumerate(objects):
  px,py,pw,ph=(round(v*unit) for v in (x,y,w,h))
  if tier==640 and typ in atlas:
   sx,sy,sw,sh,first=atlas[typ];visual.append(obj(100+i,name,px,py,pw,ph,'atlas_sprite',tileset_firstgid=first,source_x=sx,source_y=sy,source_width=sw,source_height=sh))
  else:visual.append(obj(100+i,name,px,py,pw,ph,'sprite',sprite=f'comparison/{tier}/{typ}.png'))
  if solid:coll.append(obj(300+i,name+' base',round((x+2)*unit),round((y+h-4)*unit),round((w-4)*unit),round(4*unit)))
 ol('props_depth',visual);tl('props_front',[0]*(W*H));tl('overhead',[0]*(W*H))
 bounds=[obj(200,'north',0,0,W*tile,3*tile),obj(201,'south',0,(H-1)*tile,W*tile,tile),obj(202,'west',0,0,tile,H*tile),obj(203,'east',(W-1)*tile,0,tile,H*tile)]
 for i,x in enumerate((24,48,72)):bounds += [obj(210+2*i,'divider upper',x*tile,3*tile,tile,5*tile),obj(211+2*i,'divider lower',x*tile,14*tile,tile,5*tile)]
 ol('collision',bounds+coll)
 fw=round(24*unit);fh=round(48*unit)
 if tier==640:girl='third_party/character48/female_idle.png';frames=12;girlkw={'palette_map':'palettes/character48_girl_night.json'}
 else:girl=f'comparison/{tier}/girl_idle.png';frames=4;girlkw={}
 entities=[obj(500,'redhead',round(632*unit),round(56*unit),fw,fh,'character',sprite=girl,frame_width=fw,frame_height=fh,frames=frames,fps=8.0 if tier==640 else 4.0,foot_width=round(12*unit),foot_height=round(8*unit),interaction_distance=round(28*unit),message='...',**girlkw),obj(501,'clock',round(480*unit),round(48*unit),round(16*unit),round(16*unit),'inspect',interaction_distance=round(32*unit),message='A quiet clock.'),obj(502,'oven',round(144*unit),round(48*unit),round(24*unit),round(32*unit),'inspect',interaction_distance=round(32*unit),message='The oven is cold.')]
 ol('entities',entities);ol('triggers',[]);ol('spawns',[obj(600,'start',round(576*unit),round(120*unit)),obj(601,'view_kitchen',round(176*unit),round(144*unit)),obj(602,'view_corridor',round(944*unit),round(144*unit)),obj(603,'view_bedroom',round(1328*unit),round(144*unit))])
 lights=[obj(700,'entry window',round(444*unit),round(48*unit),color='#9fb7c9',radius=round(60*unit),intensity=0.3,enabled=True),obj(701,'bed lamp',round(1332*unit),round(244*unit),color='#e0a457',radius=round(45*unit),intensity=0.4,enabled=True)]
 ol('lights',lights)
 if tier==640:
  player='third_party/character48/male_walk.png';idle_player='third_party/character48/male_idle.png';pkw={'player_palette':'palettes/character48_max_night.json','player_walk_frames':12,'player_idle_frames':12,'player_walk_fps':14.0,'player_idle_fps':4.0,'player_row_down':0,'player_row_up':3,'player_row_left':1,'player_row_right':2,'player_idle_sprite':idle_player}
 else:player=f'comparison/{tier}/player_walk.png';pkw={}
 props=[prop('player_sprite',player),prop('player_frame_width',fw),prop('player_frame_height',fh),prop('player_foot_width',round(12*unit)),prop('player_foot_height',round(8*unit)),prop('player_speed',70.0*unit)]+[prop(k,v) for k,v in pkw.items()]
 ts=[dict(firstgid=1,source=f'../comparison/{tier}/tiles.tsj')]
 if tier==640:ts += [dict(firstgid=65,source='../tilesets/pixel_lands_interiors_32.tsj'),dict(firstgid=105,source='../tilesets/superretro_32.tsj')]
 m=dict(type='map',version='1.10',tiledversion='1.10.2',orientation='orthogonal',renderorder='right-down',width=W,height=H,tilewidth=tile,tileheight=tile,infinite=False,nextlayerid=len(layers)+1,nextobjectid=800,layers=layers,tilesets=ts,properties=props)
 n.save(R/'rooms'/f'mansion_compare_{tier}.tmj',(json.dumps(m,ensure_ascii=False,indent=2)+'\n').encode())
print('Three comparable maps and native-resolution art tiers generated; existing files kept unless --force.')
