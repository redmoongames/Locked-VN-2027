#!/usr/bin/env python3
"""A small editable 320x180 room composed from the supplied Essentials sheets."""
import json
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'assets/exploration'
D=R/'third_party/dev_essentials'
for name,w in [('modern',848),('medieval',800)]:
 cols=w//16
 ts={'type':'tileset','version':'1.10','name':'dev_essentials_'+name,'tilewidth':16,'tileheight':16,'tilecount':cols*16,'columns':cols,'image':name+'.png','imagewidth':w,'imageheight':256,'margin':0,'spacing':0,'properties':[{'name':'palette_map','type':'string','value':'palettes/dev_essentials_night.json'}]}
 (D/(name+'.tsj')).write_text(json.dumps(ts,indent=2)+'\n')
palette=json.loads((R/'palettes/furniture_art640.json').read_text())
palette['colors']={'#2f2819':'#20283b','#302b1a':'#233752','#2b2116':'#111a2e','#37574a':'#233752','#263c33':'#1a2941','#42392f':'#1a2941','#3f362b':'#233752','#3d342a':'#20283b'}
(R/'palettes/dev_essentials_night.json').write_text(json.dumps(palette,indent=2)+'\n')
rug_palette=dict(palette);rug_palette['colors']=dict(palette['colors'],**{'#08090f':'#233752','#25334e':'#233752'})
(R/'palettes/dev_essentials_rug.json').write_text(json.dumps(rug_palette,indent=2)+'\n')
rug_ts={'type':'tileset','version':'1.10','name':'dev_essentials_blue_carpet','tilewidth':16,'tileheight':16,'tilecount':53*16,'columns':53,'image':'modern.png','imagewidth':848,'imageheight':256,'margin':0,'spacing':0,'properties':[{'name':'palette_map','type':'string','value':'palettes/dev_essentials_rug.json'}]}
(D/'modern_rug.tsj').write_text(json.dumps(rug_ts,indent=2)+'\n')
base=json.loads((R/'rooms/mansion_compare_640_pixel320_mana.tmj').read_text())
props=base['properties']
def setprop(props,key,value):
 p=next((p for p in props if p['name']==key),None);typ='bool' if isinstance(value,bool) else 'float' if isinstance(value,float) else 'int' if isinstance(value,int) else 'string'
 if p:p.update(type=typ,value=value)
 else:props.append({'name':key,'type':typ,'value':value})
for k,v in {'player_foot_width':12,'player_foot_height':8,'player_speed':63.0}.items():setprop(props,k,v)
W,H=20,11; first_modern=1;first_medieval=849
# All tiles use native 16px cells in the two supplied external sheets.
def tile(first,x,y,columns):return first+(y//16)*columns+x//16
floor_gid=tile(849,592,112,50); wall=tile(1,640,144,53)
under=[floor_gid]*(W*H);walls=[0]*(W*H)
for y in range(H):
 for x in range(W):
  if y in (0,1,2):walls[y*W+x]=wall
# Use the blue diamond sample, avoiding neighbouring sprites below the sample.
for y in range(5,9):
 for x in range(5,14):
  under[y*W+x]=tile(1649,240,32,53)
layers=[]
def tl(name,data):layers.append({'id':len(layers)+1,'name':name,'type':'tilelayer','width':W,'height':H,'x':0,'y':0,'visible':True,'opacity':1,'data':data})
def ol(name,items):layers.append({'id':len(layers)+1,'name':name,'type':'objectgroup','x':0,'y':0,'visible':True,'opacity':1,'objects':items,'draworder':'topdown'})
def p(name,v):return {'name':name,'type':'bool' if isinstance(v,bool) else 'float' if isinstance(v,float) else 'int' if isinstance(v,int) else 'string','value':v}
def obj(i,name,x,y,w=0,h=0,typ='',**kw):return {'id':i,'name':name,'type':typ,'x':x,'y':y,'width':w,'height':h,'rotation':0,'visible':True,'properties':[p(k,v) for k,v in kw.items()]}
def art(i,name,kind,sx,sy,w,h,x,y):return obj(i,name,x,y,w,h,'atlas_sprite',tileset_firstgid=1 if kind=='modern' else 849,source_x=sx,source_y=sy,source_width=w,source_height=h)
tl('floor',under);tl('walls',walls);tl('props_back',[0]*(W*H))
# Keep every source pixel native: these are rectangular atlas selections, not AI redraws.
visuals=[
 art(100,'bed','medieval',405,120,40,49,16,54),
 art(101,'dresser','medieval',256,64,32,32,72,46),
 art(102,'window','modern',656,16,32,32,156,6),
 art(103,'painting_left','modern',600,16,16,24,136,13),
 art(104,'painting_right','modern',632,16,16,24,202,13),
 art(105,'cabinet','medieval',320,96,48,32,256,46),
 art(106,'sofa','modern',243,186,42,22,224,104),
 art(107,'table','medieval',245,179,37,28,136,119),
 art(108,'chair_left','medieval',466,183,12,24,112,123),
 art(109,'chair_right','medieval',514,183,12,24,192,123),
 art(110,'fireplace','modern',376,48,32,44,192,42),
 art(111,'vase','modern',401,11,30,26,266,88),
 art(112,'entry_door','modern',528,16,32,48,8,0),
]
ol('props_depth',visuals);tl('props_front',[0]*(W*H));tl('overhead',[0]*(W*H))
coll=[obj(200,'north wall',0,0,320,48),obj(201,'south wall',0,168,320,8),obj(202,'west wall',0,0,8,176),obj(203,'east wall',312,0,8,176)]
# Low bases allow walking behind furniture; all geometry remains in Tiled.
for i,name,dx,dy,dw,dh in [(210,'bed',20,96,32,7),(211,'dresser',76,72,24,6),(212,'cabinet',260,72,40,6),(213,'sofa',228,120,34,6),(214,'table',140,141,29,6),(215,'chair_left',113,142,10,5),(216,'chair_right',193,142,10,5),(217,'fireplace',195,80,26,6)]:coll.append(obj(i,name+' base',dx,dy,dw,dh))
ol('collision',coll)
old=next(o for l in base['layers'] if l['name']=='entities' for o in l['objects'] if o['name']=='redhead')
old.update(x=246-32,y=103-45,width=64,height=64)
for k,v in {'foot_width':12,'foot_height':8,'foot_offset':-19,'depth_offset':-19,'interaction_distance':28}.items():setprop(old['properties'],k,v)
entities=[old,obj(501,'bed_inspect',16,76,48,25,'inspect',interaction_distance=24,message='Someone once slept here.'),obj(502,'fireplace_inspect',192,60,32,32,'inspect',interaction_distance=24,message='The hearth is cold.')]
ol('entities',entities);ol('triggers',[]);ol('spawns',[obj(600,'start',160,113)])
ol('lights',[obj(700,'moon',172,44,color='#9fb7c9',radius=55,intensity=0.3,enabled=True),obj(701,'fireplace',208,83,color='#e0a457',radius=28,intensity=0.18,enabled=True)])
m={'type':'map','version':'1.10','tiledversion':'1.10.2','orientation':'orthogonal','renderorder':'right-down','width':W,'height':H,'tilewidth':16,'tileheight':16,'infinite':False,'nextlayerid':len(layers)+1,'nextobjectid':800,'layers':layers,'tilesets':[{'firstgid':1,'source':'../third_party/dev_essentials/modern.tsj'},{'firstgid':849,'source':'../third_party/dev_essentials/medieval.tsj'},{'firstgid':1649,'source':'../third_party/dev_essentials/modern_rug.tsj'}],'properties':props}
(R/'rooms/mansion_essentials_bedroom.tmj').write_text(json.dumps(m,ensure_ascii=False,indent=2)+'\n')
print('Built a 20x11 16px-tile bedroom from both supplied sheets')
