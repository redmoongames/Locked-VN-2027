#!/usr/bin/env python3
"""Keep room topology, object identities and furniture bases in the refined map."""
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1] / 'assets/exploration/rooms'
old = json.loads((root / 'mansion_compare_640.tmj').read_text())
new = json.loads((root / 'mansion_compare_640_refined.tmj').read_text())
ol = {layer['name']: layer for layer in old['layers']}
nl = {layer['name']: layer for layer in new['layers']}
for layer in ('floor', 'walls'):
    assert ol[layer]['data'] == nl[layer]['data'], layer
before = {o['name']: o for o in ol['props_depth']['objects']}
after = {o['name']: o for o in nl['props_depth']['objects']}
assert len(before) == len(after) == 31 and before.keys() == after.keys()
for name in before:
    a, b = before[name], after[name]
    assert a['x'] + a['width']/2 == b['x'] + b['width']/2, name
    if a['y'] + a['height'] >= b['height']:
        assert a['y'] + a['height'] == b['y'] + b['height'], name
for name in ('entry_sofa', 'hall_sofa'):
    assert after[name]['width'] == 96 and after[name]['height'] == 56
collisions = {o['name']: o for o in nl['collision']['objects']}
for name, o in after.items():
    base = collisions.get(name + ' base')
    if base and o['type'] == 'sprite' and any(p.get('value', '').startswith(('comparison/640_refined/', 'objects/')) for p in o['properties'] if isinstance(p.get('value'), str)):
        assert base['x'] == o['x'] + 4 and base['width'] == o['width'] - 8, name
        assert base['y'] == o['y'] + o['height'] - 8 and base['height'] == 8, name
print('Refined map retains layout and object anchors, with updated furniture bases')
