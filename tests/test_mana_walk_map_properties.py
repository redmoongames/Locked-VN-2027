#!/usr/bin/env python3
"""Verify movement speeds and reversible frame lists in both playable maps."""
import json
from pathlib import Path
root=Path(__file__).resolve().parents[1]/'assets/exploration/rooms'
for name,previous in [('mansion_compare_640_pixel320_mana',140.0),('mansion_essentials_bedroom',70.0)]:
 m=json.loads((root/(name+'.tmj')).read_text())
 p={item['name']:item['value'] for item in m['properties']}
 assert abs(p['player_speed']-previous*0.9)<1e-6,name
 assert abs(p['player_mana_walk_cycle']-6.0/14.0)<1e-7,name
 assert json.loads(p['player_mana_walk_down'])==[48,49,50],name
 assert json.loads(p['player_mana_walk_up'])==[52,53,54],name
 assert json.loads(p['player_mana_walk_side'])==[64,66,67,69],name
print('Movement speed is 10% lower; frame selections and cycle are explicit in both maps')
