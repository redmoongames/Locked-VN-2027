#!/usr/bin/env python3
"""Art map preserves the room and uses one integer sampling scale for all props."""
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1] / 'assets/exploration'
before = json.loads((root/'rooms/mansion_compare_640_refined.tmj').read_text())
after = json.loads((root/'rooms/mansion_compare_640_art.tmj').read_text())
def layers(m): return {layer['name']: layer for layer in m['layers']}
a, b = layers(before), layers(after)
for name in ('floor','walls','entities','triggers','spawns'):
    assert a[name] == b[name], name
orig = {o['name']:o for o in a['props_depth']['objects']}
current = {o['name']:o for o in b['props_depth']['objects']}
assert len(orig) == len(current) == 31 and orig.keys() == current.keys()
art = [o for o in current.values() if o['type']=='atlas_sprite' and any(p['name']=='tileset_firstgid' and p['value']>=169 for p in o['properties'])]
assert len(art)==21
for o in art:
    p={v['name']:v['value'] for v in o['properties']}
    assert p['source_width']==o['width']*4 and p['source_height']==o['height']*4, o['name']
    assert abs((o['x']+o['width']/2)-(orig[o['name']]['x']+orig[o['name']]['width']/2))<=0.5, o['name']
palette=json.loads((root/'palettes/furniture_art640.json').read_text())
assert palette['alpha_threshold']==128 and len(palette['nearest_colors'])>=20
assert len([t for t in after['tilesets'] if 'furniture_art640' in t['source']])==3
print('Art map retains the room, patrols and anchors; 21 props use a common 4:1 atlas sampling')
