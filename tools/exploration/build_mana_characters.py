#!/usr/bin/env python3
"""Assemble the supplied Mana Seed sample as data-driven character layers."""
import json
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'assets/exploration'
palette=json.loads((R/'palettes/furniture_art640.json').read_text())['nearest_colors']
for c in ('#0d0b0c','#7a1f1f','#a83232','#e0423f'):
 if c not in palette:palette.append(c)
base={'#181818':'#0b1020','#f8d8b8':'#e5bd91','#d89878':'#d2986a','#885848':'#aa7657'}
def save(name,overrides):
 (R/'palettes'/('mana_'+name+'.json')).write_text(json.dumps({'nearest_colors':palette,'alpha_threshold':128,'colors':dict(base,**overrides)},indent=2)+'\n')
save('body',{})
save('max_shirt',{'#205040':'#1a2941','#289860':'#233752','#58e0a0':'#385778'})
save('max_pants',{'#205040':'#111a2e','#289860':'#1a2941','#58e0a0':'#233752'})
save('shoes',{'#205040':'#18142a','#289860':'#382c4d','#58e0a0':'#524262'})
save('hoshi_shirt',{'#205040':'#7a1f1f','#289860':'#a83232','#58e0a0':'#e0423f'})
save('hoshi_shorts',{'#205040':'#20283b','#289860':'#344765','#58e0a0':'#576888'})
keys=['#503850','#686878','#8898a0','#c8c8b8','#f8f0e0']
save('max_hair',dict(zip(keys,['#25191c','#492922','#733b27','#a45a32','#db8b48'])))
save('hoshi_hair',dict(zip(keys,['#492922','#733b27','#a45a32','#c95e36','#e88b4e'])))
def layer(sprite,pal,crop=64):return {'sprite':'third_party/mana_seed/'+sprite+'.png','palette':'palettes/mana_'+pal+'.json','crop':crop}
hero=[layer('body','body'),layer('shoes','shoes'),layer('pants','max_pants'),layer('shirt','max_shirt'),layer('hair_max','max_hair')]
hoshi=[layer('body','body'),layer('shoes','shoes'),layer('pants','hoshi_shorts',38),layer('shirt_female','hoshi_shirt'),layer('hair_hoshi','hoshi_hair')]
m=json.loads((R/'rooms/mansion_compare_640_pixel320_v2.tmj').read_text())
def setprop(props,key,value):
 p=next((p for p in props if p['name']==key),None)
 typ='bool' if isinstance(value,bool) else 'int' if isinstance(value,int) else 'float' if isinstance(value,float) else 'string'
 if p:p.update(type=typ,value=value)
 else:props.append({'name':key,'type':typ,'value':value})
props=m['properties'];props[:]=[p for p in props if p['name']!='player_idle_sprite']
for key,val in {'player_sprite':'third_party/mana_seed/body.png','player_palette':'palettes/mana_body.json','player_frame_width':64,'player_frame_height':64,'player_walk_frames':6,'player_idle_frames':1,'player_walk_fps':14.0,'player_idle_fps':4.0,'player_speed':126.0,'player_mana':True,'player_mana_layers':json.dumps(hero,separators=(',',':')),'player_mana_walk_cycle':6.0/14.0,'player_mana_walk_down':'[48,49,50]','player_mana_walk_up':'[52,53,54]','player_mana_walk_side':'[64,66,67,69]'}.items():setprop(props,key,val)
o=next(o for l in m['layers'] if l['name']=='entities' for o in l['objects'] if o['name']=='redhead')
cx=o['x']+o['width']/2;feet=o['y']+o['height'];o.update(x=round(cx-64),y=round(feet-90),width=128,height=128)
for key,val in {'sprite':'third_party/mana_seed/body.png','palette_map':'palettes/mana_body.json','frame_width':64,'frame_height':64,'frames':1,'mana':True,'mana_long_hair':True,'mana_layers':json.dumps(hoshi,separators=(',',':')),'depth_offset':-38,'foot_offset':-38}.items():setprop(o['properties'],key,val)
(R/'rooms/mansion_compare_640_pixel320_mana.tmj').write_text(json.dumps(m,ensure_ascii=False,indent=2)+'\n')
print('Created Mana Seed sample characters and palette profiles')
