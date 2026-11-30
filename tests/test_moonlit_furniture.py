"""The moonlit map must preserve the layout and use separate furniture sheets."""
import copy
import json
from pathlib import Path
root=Path(__file__).resolve().parents[1]/'assets/exploration'
base=json.loads((root/'rooms/mansion_compact_320.tmj').read_text())
night=json.loads((root/'rooms/mansion_compact_night_320.tmj').read_text())
assert night['tilesets'][:-2]==base['tilesets']
assert [(x['firstgid'],x['source']) for x in night['tilesets'][-2:]]==[(2700,'../moonlit_furniture/modern_moonlit.tsj'),(3600,'../moonlit_furniture/medieval_moonlit.tsj')]
restored=copy.deepcopy(night);restored['tilesets']=restored['tilesets'][:-2]
changed=0
for layer in restored['layers']:
    for obj in layer.get('objects',[]):
        for prop in obj.get('properties',[]):
            if prop['name']=='tileset_firstgid' and prop['value'] in (2700,3600):
                prop['value']={2700:1,3600:849}[prop['value']];changed+=1
assert changed==24
assert restored==base, 'Night variant changed geometry, entities or object placement'
for name in ('modern','medieval'):
    ts=json.loads((root/f'moonlit_furniture/{name}_moonlit.tsj').read_text())
    assert (root/'moonlit_furniture'/ts['image']).is_file()
print('Moonlit variant keeps the layout and uses separate furniture sheets')
