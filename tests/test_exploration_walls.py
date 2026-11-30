#!/usr/bin/env python3
"""Verify the wall palette and perimeter geometry of the two prototype rooms."""
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1] / 'assets' / 'exploration'
wall = json.loads((root / 'tilesets' / 'mansion_480_walls.tsj').read_text())
roles = {entry['id']: next(p['value'] for p in entry['properties'] if p['name'] == 'role') for entry in wall['tiles']}
assert len(set(roles.values())) == 16
for name in ('mansion_480_entry', 'mansion_480_corridor'):
    m = json.loads((root / 'rooms' / (name + '.tmj')).read_text())
    layer = next(l for l in m['layers'] if l['name'] == 'walls')
    first = next(t['firstgid'] for t in m['tilesets'] if t['source'] == '../tilesets/mansion_480_walls.tsj')
    w, h = m['width'], m['height']
    def role(x, y):
        gid = layer['data'][y * w + x]
        return roles.get(gid - first, '<invalid>')
    expected = {(0, 0): 'north_west_cap', (w-1, 0): 'north_east_cap',
                (0, 1): 'north_west_join', (w-1, 1): 'north_east_join',
                (0, h-1): 'south_west', (w-1, h-1): 'south_east'}
    for (x, y), want in expected.items():
        assert role(x, y) == want, (name, x, y, role(x, y), want)
    for x in range(1, w-1):
        assert role(x, 0) == 'north_cap', (name, x, 0)
        assert role(x, 1) == 'north_face', (name, x, 1)
        assert role(x, h-1) in ('south', 'south_variation'), (name, x, h-1)
    for y in range(2, h-1):
        assert role(0, y) in ('west', 'west_pillar'), (name, 0, y)
        assert role(w-1, y) in ('east', 'east_pillar'), (name, w-1, y)
print('Wall types and perimeter layout verified for both rooms')
