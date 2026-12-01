#!/usr/bin/env python3
"""Validate the supported Tiled subset and PNG palette without third-party modules."""
import json, struct, zlib, sys
from functools import lru_cache
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'assets/exploration'; errors=[]
PALETTE={bytes.fromhex(x) for x in '0d0b0c 1b1414 2a1f1b 3a2a22 4a3527 6b4a33 7a6a58 948471 b8a894 d8c7ae 7a1f1f a83232 e0423f e0a457 9fb7c9 6f8ba0 3f5a52 2b3b3a c9c2b4 8a8f7a 101820 1c2a30'.split()}
# Palettes are source assets, shared by rendering and validation.
for palette in (R/'palettes').glob('*.gpl'):
 for line in palette.read_text().splitlines():
  parts=line.split()
  if len(parts)>=3 and all(v.isdigit() for v in parts[:3]):
   rgb=tuple(map(int,parts[:3]))
   if all(0<=v<=255 for v in rgb): PALETTE.add(bytes(rgb))
def err(where,msg): errors.append(f'{where}: {msg}')
def read(path):
 try: return json.loads(path.read_text())
 except Exception as e: err(path.name,str(e)); return {}
# These sprites are rendered with their own authored colors. Keep checking their
# PNG format, alpha channel and dimensions.
OWN_PALETTE = {'architecture_320/entry_door_16.png', 'characters/mari_idle.png'}
@lru_cache(maxsize=None)
def png(path, palette_path=None, allow_partial_alpha=False):
 try:
  check_colors = path.relative_to(R).as_posix() not in OWN_PALETTE
  mapping=None;nearest=None
  if palette_path:
   palette=read(palette_path);mapping=palette.get('colors',{});drop_partial=palette.get('drop_partial_alpha',False);nearest=palette.get('nearest_colors');threshold=palette.get('alpha_threshold',-1)
   if nearest:
    if not isinstance(threshold,int) or not 0<=threshold<=255:raise ValueError('invalid binary alpha threshold')
    if any(not isinstance(c,str) or len(c)!=7 or c[0]!='#' or bytes.fromhex(c[1:]) not in PALETTE for c in nearest):raise ValueError('nearest color outside mansion palette')
   elif not mapping:raise ValueError('empty palette mapping')
  b=path.read_bytes(); assert b[:8]==b'\x89PNG\r\n\x1a\n'; pos=8; raw=b''
  while pos<len(b):
   n=struct.unpack_from('>I',b,pos)[0];typ=b[pos+4:pos+8];d=b[pos+8:pos+8+n];pos+=12+n
   if typ==b'IHDR': w,h,depth,color,_,_,interlace=struct.unpack('>IIBBBBB',d)
   if typ==b'IDAT': raw+=d
   if typ==b'IEND': break
  if depth!=8 or color!=6 or interlace: raise ValueError('expected non-interlaced 8-bit RGBA PNG')
  raw=zlib.decompress(raw); stride=w*4; prev=[0]*stride; p=0
  for y in range(h):
   f=raw[p];p+=1; row=list(raw[p:p+stride]);p+=stride
   for i in range(stride):
    a=row[i-4] if i>=4 else 0;u=prev[i];ul=prev[i-4] if i>=4 else 0
    if f==1: row[i]=(row[i]+a)&255
    elif f==2: row[i]=(row[i]+u)&255
    elif f==3: row[i]=(row[i]+(a+u)//2)&255
    elif f==4:
     q=a+u-ul;ds=[abs(q-a),abs(q-u),abs(q-ul)];row[i]=(row[i]+[a,u,ul][ds.index(min(ds))])&255
    elif f!=0: raise ValueError('invalid PNG filter')
   for i in range(0,stride,4):
    alpha=row[i+3]
    if nearest:
     continue  # Runtime quantizes alpha and every source color to this verified palette.
    if mapping is not None:
     if alpha not in (0,255):
      if drop_partial:continue
      raise ValueError('partial alpha not explicitly handled')
     if alpha:
      source='#'+bytes(row[i:i+3]).hex();target=mapping.get(source)
      if not target:raise ValueError('unmapped source color '+source)
      if len(target)!=7 or not target.startswith('#') or len(bytes.fromhex(target[1:]))!=3:raise ValueError('invalid mapped color: '+target)
    else:
     if alpha not in (0,255) and not allow_partial_alpha: raise ValueError('non-binary alpha')
     if alpha and check_colors and bytes(row[i:i+3]) not in PALETTE: raise ValueError('color outside mansion palette')
   prev=row
  return w,h
 except Exception as e: err(str(path.relative_to(R)),f'PNG: {e}');return 0,0
def props(o): return {p['name']:p.get('value') for p in o.get('properties',[])}
def mana_layers(name,label,spec):
 try:
  layers=json.loads(spec)
  if not isinstance(layers,list) or not 1<=len(layers)<=12:raise ValueError('expected 1–12 layers')
  for item in layers:
   sprite=item['sprite'];palette=item['palette'];crop=item.get('crop',64)
   if not all(isinstance(x,str) and x and '..' not in Path(x).parts and not Path(x).is_absolute() for x in (sprite,palette)) or not isinstance(crop,int) or not 1<=crop<=64:raise ValueError('invalid layer path or crop')
   w,h=png(R/sprite,R/palette)
   if w<1024 or h<320:raise ValueError(f'{sprite}: sheet too small')
 except Exception as e:err(name,f'{label}: invalid Mana layers: {e}')
def intersects(x,y,o): return x-7<o.get('x',0)+o.get('width',0) and x+7>o.get('x',0) and y-8<o.get('y',0)+o.get('height',0) and y>o.get('y',0)
required={'floor','walls','props_back','props_depth','props_front','overhead','collision','entities','triggers','spawns','lights'}
repair_frames={'floor':14,'bed':33,'mari_bed':29,'lantern':14,'window':40,
               'kitchen_leak':8,'kitchen_floor':10,'kitchen_pile':9}
maps={p.stem:read(p) for p in (R/'rooms').glob('*.tmj')}
for name,m in maps.items():
 tile_size=m.get('tilewidth',0)
 if tile_size not in (16,24,32) or m.get('tileheight')!=tile_size or m.get('orientation')!='orthogonal' or m.get('infinite'): err(name,'expected finite orthogonal 16x16, 24x24 or 32x32 map')

 mp=props(m); player=mp.get('player_sprite')
 if mp.get('player_mana'):
  mana_layers(name,'player',mp.get('player_mana_layers',''))
  for key in ('player_mana_walk_down','player_mana_walk_up','player_mana_walk_side'):
   if key in mp:
    try:
     seq=json.loads(mp[key])
     if not isinstance(seq,list) or not 1<=len(seq)<=64 or any(type(x)!=int or not 0<=x<80 for x in seq):raise ValueError('expected 1–64 cell indices in [0,79]')
    except Exception as e:err(name,f'{key}: {e}')
  if 'player_mana_walk_cycle' in mp and (not isinstance(mp['player_mana_walk_cycle'],(int,float)) or not 0<mp['player_mana_walk_cycle']<100):err(name,'invalid Mana walk cycle duration')
 if player:
  fw=mp.get('player_frame_width',0);fh=mp.get('player_frame_height',0)
  if '..' in Path(player).parts or Path(player).is_absolute() or not isinstance(fw,int) or not isinstance(fh,int) or fw<=0 or fh<=0:err(name,'invalid player sprite properties')
  else:
   palette=mp.get('player_palette');palette_path=R/palette if palette and '..' not in Path(palette).parts and not Path(palette).is_absolute() else None
   if palette and not palette_path:err(name,'invalid player palette')
   walk_frames=mp.get('player_walk_frames',3);idle_frames=mp.get('player_idle_frames',1)
   sw,sh=png(R/player,palette_path)
   if sw<fw*walk_frames or sh<fh*4:err(name,f'player spritesheet too small: {sw}x{sh}, expected {walk_frames}x4 frames of {fw}x{fh}')
   idle=mp.get('player_idle_sprite')
   if idle:
    if '..' in Path(idle).parts or Path(idle).is_absolute():err(name,'invalid player idle sprite')
    else:
     iw,ih=png(R/idle,palette_path)
     if iw<fw*idle_frames or ih<fh*4:err(name,'player idle spritesheet too small')
 layers={l.get('name'):l for l in m.get('layers',[])}
 for layer in sorted(required-layers.keys()): err(name,'missing layer '+layer)
 sets=[]; set_images={}
 for s in m.get('tilesets',[]):
  path=(R/'rooms'/s.get('source','')).resolve();t=read(path)
  if (t.get('tilewidth'),t.get('tileheight'))!=(tile_size,tile_size): err(name,f'{path.name}: tileset must match {tile_size}x{tile_size} map')
  if not t.get('image'): err(name,f'{path.name}: missing image');continue
  tp=props(t);pal=tp.get('palette_map');
  if pal and ('..' in Path(pal).parts or Path(pal).is_absolute()):err(name,f'{path.name}: invalid palette path');pal=None
  w,h=png(path.parent/t['image'],R/pal if pal else None);set_images[s.get('firstgid',0)]=(w,h);margin=t.get('margin',0);spacing=t.get('spacing',0);cols=t.get('columns',0);count=t.get('tilecount',0)
  if cols<=0 or count<=0 or w!=t.get('imagewidth') or h!=t.get('imageheight') or margin*2+cols*tile_size+max(0,cols-1)*spacing>w or margin*2+((count+max(cols,1)-1)//max(cols,1))*tile_size+max(0,(count+max(cols,1)-1)//max(cols,1)-1)*spacing>h: err(name,f'{path.name}: invalid atlas dimensions')
  sets.append((s.get('firstgid',0),count))
 sets.sort()
 for i,(first,count) in enumerate(sets):
  if first<1 or (i and first<sets[i-1][0]+sets[i-1][1]): err(name,'invalid or overlapping tileset GID ranges')
 def gid(g,where):
  if g & 0xf0000000: err(name,f'{where}: unsupported transform flags');return
  if g and not any(a<=g<a+n for a,n in sets): err(name,f'{where}: invalid GID {g}')
 for l in m.get('layers',[]):
  if l.get('type')=='tilelayer':
   if len(l.get('data',[]))!=m.get('width',0)*m.get('height',0): err(name,f"{l.get('name')}: incorrect layer size or unsupported encoding")
   for g in l.get('data',[]): gid(g,l.get('name'))
  elif l.get('type')=='objectgroup':
   for o in l.get('objects',[]):
    gid(o.get('gid',0),o.get('name','object'))
    if l.get('name')=='props_depth' and o.get('type')=='atlas_sprite':
     p=props(o);first=p.get('tileset_firstgid',0);sx=p.get('source_x',-1);sy=p.get('source_y',-1);sw=p.get('source_width',0);sh=p.get('source_height',0);size=set_images.get(first)
     ow,oh=o.get('width',0),o.get('height',0)
     if not size or not all(isinstance(v,int) for v in (sx,sy,sw,sh,ow,oh)) or sx<0 or sy<0 or sw<=0 or sh<=0 or ow<=0 or oh<=0 or sx+sw>size[0] or sy+sh>size[1] or sw%ow or sh%oh or sw//ow!=sh//oh:err(name,f"{o.get('name')}: invalid integer-scaled atlas sprite rectangle")
    if l.get('name')=='props_depth' and o.get('type')=='sprite':
     op=props(o);sp=op.get('sprite','');repair=op.get('repair_prop')
     if not sp or '..' in Path(sp).parts or Path(sp).is_absolute() or o.get('width',0)<=0 or o.get('height',0)<=0: err(name,f"{o.get('name')}: invalid sprite object")
     elif repair and repair not in repair_frames: err(name,f"{o.get('name')}: unknown repair sprite {repair}")
     else:
      sw,sh=png(R/sp,allow_partial_alpha=bool(repair))
      frames=repair_frames.get(repair,1)
      if (sw,sh)!=(o.get('width')*frames,o.get('height')):err(name,f"{o.get('name')}: sprite dimensions {sw}x{sh} do not match {frames} object frame(s)")
  else: err(name,f"{l.get('name')}: unsupported layer type")
 ids=set();collisions=layers.get('collision',{}).get('objects',[])
 for o in layers.get('spawns',{}).get('objects',[]):
  for c in collisions:
   if intersects(o.get('x',0),o.get('y',0),c): err(name,f"spawn {o.get('name')} intersects {c.get('name')}")
 for ln in ('entities','triggers'):
  for o in layers.get(ln,{}).get('objects',[]):
   ident=props(o).get('id',o.get('name',''));label=o.get('name','object')
   if not ident or ident in ids: err(name,f'{label}: missing or duplicate interactive id {ident}')
   ids.add(ident);p=props(o); target=p.get('target_room')
   if o.get('type',o.get('class'))=='door':
    for door_prop in ('sprite_closed','sprite_open'):
     sprite=p.get(door_prop)
     if sprite:
      if '..' in Path(sprite).parts or Path(sprite).is_absolute():err(name,f'{label}: invalid door sprite path')
      else:
       sw,sh=png(R/sprite)
       if (sw,sh)!=(o.get('width'),o.get('height')):err(name,f'{label}: {door_prop} dimensions do not match object')
   if o.get('type',o.get('class'))=='pickup' and p.get('sprite'):
    sprite=p['sprite']
    if '..' in Path(sprite).parts or Path(sprite).is_absolute(): err(name,f'{label}: invalid pickup sprite path')
    else: png(R/sprite)
   if o.get('type',o.get('class'))=='character':
    sprite=p.get('sprite','');fw=p.get('frame_width',32);fh=p.get('frame_height',48);frames=p.get('frames',1);fps=p.get('fps',1)
    combat='combat_hp' in p
    if not sprite or '..' in Path(sprite).parts or Path(sprite).is_absolute() or not all(isinstance(v,(int,float)) and v>0 for v in (fw,fh,frames,fps)): err(name,f'{label}: invalid character sprite properties')
    else:
     palette=p.get('palette_map');palette_path=R/palette if palette and '..' not in Path(palette).parts and not Path(palette).is_absolute() else None
     if palette and not palette_path:err(name,f'{label}: invalid character palette')
     sw,sh=png(R/sprite,palette_path,allow_partial_alpha=combat)
     atlas_frames=frames+(5 if combat else 0)
     if sw<fw*atlas_frames or sh<fh: err(name,f'{label}: sprite sheet too small for {atlas_frames} frames of {fw}x{fh}')
     if p.get('mana'): expected=(fw*(1 if tile_size==16 else 2),fh*(1 if tile_size==16 else 2))
     elif p.get('mansion_patrol'): expected=(fw//2,fh//2)
     else: expected=(fw,fh)
     if (o.get('width'),o.get('height'))!=expected:err(name,f'{label}: character dimensions do not match frame size')
    if p.get('mana'):mana_layers(name,label,p.get('mana_layers',''))
    if 'patrol_min_x' in p:
     lo=p.get('patrol_min_x');hi=p.get('patrol_max_x');speed=p.get('patrol_speed');phase=p.get('patrol_phase',0)
     if not all(isinstance(v,(int,float)) for v in (lo,hi,speed,phase)) or lo<0 or hi<=lo or speed<=0 or phase<0 or hi+o.get('width',0)>m.get('width',0)*tile_size:
      err(name,f'{label}: invalid patrol range or speed')
     else:
      fw=p.get('foot_width',14);fh=p.get('foot_height',8)
      left=lo+(o['width']-fw)/2;right=hi+(o['width']+fw)/2;top=o['y']+o['height']-fh;bottom=o['y']+o['height']
      for c in collisions:
       if left<c['x']+c['width'] and right>c['x'] and top<c['y']+c['height'] and bottom>c['y']:
        err(name,f'{label}: patrol crosses collision {c.get("name")}')
   if target:
    if target not in maps: err(name,f'{label}: target room {target} missing')
    elif p.get('target_spawn','start') not in [x.get('name') for l in maps[target].get('layers',[]) if l.get('name')=='spawns' for x in l.get('objects',[])]: err(name,f'{label}: target spawn {p.get("target_spawn","start")} missing in {target}')
for p in (R/'characters').glob('*.png'): png(p)
if errors:
 print('\n'.join(errors));sys.exit(1)
print(f'Validated {len(maps)} maps and their assets')
