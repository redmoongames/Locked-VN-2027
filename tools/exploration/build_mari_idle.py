#!/usr/bin/env python3
"""Make a two-frame, 320px-scale Marie from the existing Mana Seed sample."""
import json
from pathlib import Path
from PIL import Image, ImageDraw

R=Path(__file__).resolve().parents[2]/'assets/exploration'
S=R/'third_party/mana_seed'

def recolour(im, palette, overrides=None):
    spec=json.loads((R/'palettes'/palette).read_text());mapping={tuple(bytes.fromhex(k[1:])):tuple(bytes.fromhex(v[1:])) for k,v in spec['colors'].items()}
    if overrides:mapping.update(overrides)
    nearest=[tuple(bytes.fromhex(c[1:])) for c in spec['nearest_colors']]
    cache={}
    def colour(p):
        if p[3]<128:return (0,0,0,0)
        src=p[:3]
        if src not in cache:cache[src]=mapping.get(src,min(nearest,key=lambda c:sum((a-b)**2 for a,b in zip(src,c))))
        return (*cache[src],255)
    out=Image.new('RGBA',im.size);out.putdata([colour(p) for p in im.getdata()]);return out

hair_overrides={tuple(bytes.fromhex(a)):tuple(bytes.fromhex(b)) for a,b in [
    ('503850','453b40'),('686878','7d716c'),('8898a0','aa9a89'),('c8c8b8','d6c4ac'),('f8f0e0','f0dfc7')]}
frames=[]
for blink in (False,True):
    cell=0
    def frame_source(name):
        im=Image.open(S/(name+'.png')).convert('RGBA');x=(cell%16)*64;y=(cell//16)*64
        return im.crop((x,y,x+64,y+64))
    body=recolour(frame_source('body'),'mana_mari_body.json')
    shoes=recolour(frame_source('shoes'),'mana_shoes.json')
    pants=recolour(frame_source('pants'),'mana_max_pants.json')
    shirt=recolour(frame_source('shirt_female'),'mana_max_shirt.json')
    hair=recolour(frame_source('hair_hoshi'),'mana_hoshi_hair.json',hair_overrides)
    frame=Image.new('RGBA',(64,64));d=ImageDraw.Draw(frame)
    # Keep the original body, arms and legs intact, as for the other Mana NPC.
    for x in (23,37):
        d.rectangle((x,20,x+2,36),fill='#675a57')
        d.rectangle((x+1,21,x+2,34),fill='#d6c4ac')
    frame.alpha_composite(body);frame.alpha_composite(shoes)
    frame.alpha_composite(pants);frame.alpha_composite(shirt)
    frame.alpha_composite(hair)
    if blink:
        # Close the two eyes without changing the source body's pose or anatomy.
        d=ImageDraw.Draw(frame);d.point((30,23),fill='#df8462');d.point((33,23),fill='#df8462')
    frames.append(frame)
atlas=Image.new('RGBA',(384,64))
for i,idx in enumerate((0,0,0,0,1,0)):atlas.paste(frames[idx],(64*i,0))
path=R/'characters/mari_idle.png';atlas.save(path)
print('Created',path)
