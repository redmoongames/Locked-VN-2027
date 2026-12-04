#!/usr/bin/env python3
"""Validate the supported Tiled subset and PNG palette without third-party modules."""
import json, math, struct, zlib, sys
from functools import lru_cache
from pathlib import Path
from hoshi_room_catalog import HOSHI_ROOM_PATH, hoshi_room_entries
from mari_room_catalog import MARI_ROOM_PATH, mari_room_entries
R=Path(__file__).resolve().parents[2]/'Assets/Mansion'; errors=[]
PALETTE={bytes.fromhex(x) for x in '0d0b0c 19151a 1b1414 2a1f1b 3a2a22 4a3527 6b4a33 7a6a58 948471 b8a894 d8c7ae 7a1f1f a83232 e0423f e0a457 9fb7c9 6f8ba0 3f5a52 2b3b3a c9c2b4 8a8f7a 101820 1c2a30'.split()}
# Palettes are source assets, shared by rendering and validation.
for palette in (R/'Palettes').glob('*.gpl'):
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
OWN_PALETTE = {'Architecture/Tiles-320/entry_door_16.png', 'Characters/mari_idle.png',
               'Architecture/hall_atrium/projection.png', 'Architecture/operating_payphone.png'}
@lru_cache(maxsize=None)
def png(path, palette_path=None, allow_partial_alpha=False, own_palette=False):
 try:
  check_colors = not own_palette and path.relative_to(R).as_posix() not in OWN_PALETTE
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
sprite_catalog=read(R/'Props/Sprites/catalog.json') if (R/'Props/Sprites/catalog.json').is_file() else {}
mari_catalog_path=R/MARI_ROOM_PATH/'catalog.json'
if mari_catalog_path.is_file():
 sprite_catalog.setdefault('wall_objects',{}).update(mari_room_entries(read(mari_catalog_path),'wall_objects'))
hoshi_catalog_path=R/HOSHI_ROOM_PATH/'catalog.json'
if hoshi_catalog_path.is_file():
 sprite_catalog.setdefault('wall_objects',{}).update(hoshi_room_entries(read(hoshi_catalog_path),'wall_objects'))
gallery_catalog_path=R/'Locations/Hoshi-Corridor/catalog.json'
if gallery_catalog_path.is_file():
 sprite_catalog.setdefault('wall_objects',{}).update(read(gallery_catalog_path)['wall_objects'])
for category in ('wall_objects','hanging_objects'):
 for key,entry in sprite_catalog.get(category,{}).items():
  for variant,view in entry['views'].items():
   w,h=view['size']; columns,rows=view['footprint']; frames=view['frames']
   if (w,h)!=(16*columns,16*rows) or png(R/view['sprite'])!=(w*frames,h):
    err(category,f'{key}/{variant}: sprite size does not match mount and frame count')
maps={p.stem:read(p) for p in (R/'Maps').glob('*.tmj')}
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
  path=(R/'Maps'/s.get('source','')).resolve();t=read(path)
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
    if l.get('name')=='ring_vfx':
     p=props(o); sprite=p.get('sprite',''); w,h=o.get('width',0),o.get('height',0)
     if (o.get('type')!='ring_vfx' or not sprite or '..' in Path(sprite).parts or Path(sprite).is_absolute() or
         w!=h or w<2*tile_size or not p.get('ring_condition') or
         png(R/sprite,allow_partial_alpha=True)!=(5*w,h)):
      err(name,f"{o.get('name')}: invalid ring effect sheet or condition")
    if l.get('name')=='props_depth' and o.get('type')=='atlas_sprite':
     p=props(o);first=p.get('tileset_firstgid',0);sx=p.get('source_x',-1);sy=p.get('source_y',-1);sw=p.get('source_width',0);sh=p.get('source_height',0);size=set_images.get(first)
     ow,oh=o.get('width',0),o.get('height',0)
     if not size or not all(isinstance(v,int) for v in (sx,sy,sw,sh,ow,oh)) or sx<0 or sy<0 or sw<=0 or sh<=0 or ow<=0 or oh<=0 or sx+sw>size[0] or sy+sh>size[1] or sw%ow or sh%oh or sw//ow!=sh//oh:err(name,f"{o.get('name')}: invalid integer-scaled atlas sprite rectangle")
    if l.get('name')=='props_depth' and o.get('type')=='sprite':
     op=props(o);sp=op.get('sprite','');repair=op.get('repair_prop')
     sprite_frames=op.get('sprite_frames',1)
     if type(sprite_frames) is not int or sprite_frames<1:
      err(name,f"{o.get('name')}: invalid sprite frame count")
      sprite_frames=1
     frames=repair_frames.get(repair,sprite_frames)
     if not sp or '..' in Path(sp).parts or Path(sp).is_absolute() or o.get('width',0)<=0 or o.get('height',0)<=0: err(name,f"{o.get('name')}: invalid sprite object")
     elif repair and repair not in repair_frames: err(name,f"{o.get('name')}: unknown repair sprite {repair}")
     else:
      sw,sh=png(R/sp,allow_partial_alpha=bool(repair))
      if (sw,sh)!=(o.get('width')*frames,o.get('height')):err(name,f"{o.get('name')}: sprite dimensions {sw}x{sh} do not match {frames} object frame(s)")
     if 'power_panel' in op:
      panel=op['power_panel']
      if (type(panel) is not int or panel not in (1,2) or op.get('mount')!='wall' or frames<2 or repair or
          not any(props(entity).get('courtyard_action')==f'panel_{panel}' for entity in layers['entities']['objects'])):
       err(name,f"{o.get('name')}: invalid animated panel mount or missing interactive panel")
     if 'overlay_sprite' in op:
      overlay=op['overlay_sprite']
      if (not isinstance(overlay,str) or not overlay or '..' in Path(overlay).parts or
          Path(overlay).is_absolute() or png(R/overlay)!=(o.get('width'),o.get('height'))):
       err(name,f"{o.get('name')}: sprite overlay must match its frame")
     sections = {zone['name'] for zone in layers.get('atmosphere',{}).get('objects',[])
                 if zone.get('type')=='restoration'}
     if 'before_restoration' in op and ('floor_object_id' not in op or op['before_restoration'] not in sections):
      err(name,f"{o.get('name')}: removable floor detail needs a restoration section")
     if 'sprite_unlit' in op:
      view_categories = (('furniture_id','objects'), ('floor_object_id','floor_objects'),
                         ('wall_object_id','wall_objects'), ('hanging_object_id','hanging_objects'))
      views = {}
      for property_name, category in view_categories:
       if property_name in op:
        views = sprite_catalog.get(category,{}).get(op[property_name],{}).get('views',{})
        break
      view = views.get(op.get('variant',op.get('facing')),{})
      unlit = views.get(op.get('unlit_variant'),{})
      alt = op['sprite_unlit']
      if (unlit.get('sprite')!=alt or unlit.get('size')!=view.get('size') or
          unlit.get('footprint')!=view.get('footprint') or unlit.get('frames',1)!=1 or frames!=1 or
          op.get('lit_section') not in sections or png(R/alt)!=(o['width'],o['height'])):
       err(name,f"{o.get('name')}: invalid unlit variant or restoration section")
     for mount,category in (('wall','wall_object'),('ceiling','hanging_object')):
      if category+'_id' not in op: continue
      entry=sprite_catalog.get(category+'s',{}).get(op[category+'_id'],{})
      view=entry.get('views',{}).get(op.get('variant'),{})
      if (op.get('mount')!=mount or view.get('sprite')!=sp or
          view.get('size')!=[o.get('width'),o.get('height')] or view.get('frames')!=frames):
       err(name,f"{o.get('name')}: mount does not match its catalog entry")
      if mount=='wall':
       x,y=o['x'],o['y']; w,h=o['width'],o['height']
       mx,my=m['width'],m['height']; walls=layers['walls']['data']
       first_x=max(0,math.floor(x/tile_size)); last_x=min(mx,math.ceil((x+w)/tile_size))
       first_y=max(0,math.floor(y/tile_size)); last_y=min(my,math.ceil((y+h)/tile_size))
       if ((op.get('wall_x'),op.get('wall_y'))!=(x,y) or
           [op.get('wall_width'),op.get('wall_height')]!=view.get('footprint') or
           not any(walls[row*mx+col] for row in range(first_y,last_y) for col in range(first_x,last_x))):
        err(name,f"{o.get('name')}: missing wall at mount")
  else: err(name,f"{l.get('name')}: unsupported layer type")
 ids=set();collisions=layers.get('collision',{}).get('objects',[])
 dungeon_slots=set()
 for o in layers.get('spawns',{}).get('objects',[]):
  for c in collisions:
   if intersects(o.get('x',0),o.get('y',0),c): err(name,f"spawn {o.get('name')} intersects {c.get('name')}")
 for ln in ('entities','triggers'):
  for o in layers.get(ln,{}).get('objects',[]):
   ident=props(o).get('id',o.get('name',''));label=o.get('name','object')
   if not ident or ident in ids: err(name,f'{label}: missing or duplicate interactive id {ident}')
   ids.add(ident);p=props(o); target=p.get('target_room')
   if o.get('type',o.get('class'))=='artwork':
    artwork=p.get('artwork')
    if (not isinstance(artwork,str) or not artwork or '..' in Path(artwork).parts or Path(artwork).is_absolute() or
        not all(isinstance(p.get(key),str) and p[key].strip() for key in ('title','message','prompt'))):
     err(name,f'{label}: artwork needs a relative image path, title, caption and prompt')
    else:
     png(R/artwork,own_palette=True)
   if o.get('type',o.get('class'))=='door':
    rise=p.get('sprite_rise',0)
    if type(rise) is not int or rise<0:
     err(name,f'{label}: invalid door sprite rise');rise=0
    for door_prop in ('sprite_closed','sprite_open'):
     sprite=p.get(door_prop)
     if sprite:
      if '..' in Path(sprite).parts or Path(sprite).is_absolute():err(name,f'{label}: invalid door sprite path')
      else:
       sw,sh=png(R/sprite)
       if (sw,sh)!=(o.get('width'),o.get('height',0)+rise):err(name,f'{label}: {door_prop} dimensions do not match object')
    if any(key in p for key in ('lock_level','lock_sprite','lock_frames')):
     level,frames,sprite=p.get('lock_level'),p.get('lock_frames'),p.get('lock_sprite')
     width,height=o.get('width',0),o.get('height',0)
     if (type(level) is not int or level not in (1,2) or type(frames) is not int or not 2<=frames<=32 or
         width not in (2*tile_size,3*tile_size,4*tile_size) or height!=2*tile_size or rise or
         'story_condition' in p or p.get('hidden_fixture') or
         not all(isinstance(p.get(key),str) and p[key] for key in ('courtyard_gate','sprite_closed','sprite_open')) or
         not isinstance(sprite,str) or not sprite or '..' in sprite or Path(sprite).is_absolute()):
      err(name,f'{label}: invalid door lock')
     elif png(R/sprite)!=(width*frames,height):
      err(name,f'{label}: lock sheet dimensions do not match object')
   if o.get('type',o.get('class'))=='pickup' and p.get('sprite'):
    sprite=p['sprite']
    if '..' in Path(sprite).parts or Path(sprite).is_absolute(): err(name,f'{label}: invalid pickup sprite path')
    else: png(R/sprite)
   if o.get('type',o.get('class'))=='character':
    sprite=p.get('sprite','');fw=p.get('frame_width',32);fh=p.get('frame_height',48);frames=p.get('frames',1);fps=p.get('fps',1)
    combat=any(key in p for key in ('combat_hp','dungeon_slot','enemy_kind'))
    tier=p.get('enemy_tier','normal')
    if tier not in ('normal','legendary') or ('enemy_tier' in p and not combat):
     err(name,f'{label}: invalid enemy tier')
    flight='flee_range_tiles' in p
    if flight:
     settings=(p['flee_range_tiles'],p.get('flee_fps'),p.get('flee_speed_tiles',5.5))
     if not all(type(v) in (int,float) and math.isfinite(v) and v>0 for v in settings) or combat or p.get('mana') or 'patrol_min_x' in p:
      err(name,f'{label}: invalid flight properties')
    if 'dungeon_slot' in p:
     slot=p['dungeon_slot']
     if not mp.get('dungeon') or type(slot)!=int or not 0<=slot<4 or slot in dungeon_slots:
      err(name,f'{label}: invalid or duplicate dungeon slot')
     else: dungeon_slots.add(slot)
    if not sprite or '..' in Path(sprite).parts or Path(sprite).is_absolute() or not all(isinstance(v,(int,float)) and v>0 for v in (fw,fh,frames,fps)): err(name,f'{label}: invalid character sprite properties')
    else:
     palette=p.get('palette_map');palette_path=R/palette if palette and '..' not in Path(palette).parts and not Path(palette).is_absolute() else None
     if palette and not palette_path:err(name,f'{label}: invalid character palette')
     sw,sh=png(R/sprite,palette_path,allow_partial_alpha=combat)
     atlas_frames=frames+(5 if combat else 0)+{'lurker':2,'braid':8,'sleeves':8}.get(p.get('enemy_kind'),0)
     rows=2 if flight or tier=='legendary' else 1
     if sw<fw*atlas_frames or sh<fh*rows: err(name,f'{label}: sprite sheet too small for {rows} row(s) of {atlas_frames} frames of {fw}x{fh}')
     if sprite.startswith('Monsters/'):
      stem=(R/sprite).with_suffix('')
      eyes=stem.with_name(stem.name+'_eyes.png')
      if eyes.exists():
       body=R/sprite if sprite.endswith('_corridor.png') else stem.with_name(stem.name+'_body.png')
       if png(body,palette_path,allow_partial_alpha=combat)!=png(eyes,palette_path,allow_partial_alpha=combat):
        err(name,f'{label}: body and eyes must have matching atlases')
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
 if mp.get('dungeon') and dungeon_slots!={0,1,2,3}: err(name,'missing dungeon slots')
for p in (R/'Characters').glob('*.png'): png(p)
if errors:
 print('\n'.join(errors));sys.exit(1)
print(f'Validated {len(maps)} maps and their assets')
