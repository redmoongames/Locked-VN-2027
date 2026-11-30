#!/usr/bin/env python3
"""Draw a 32x13 native-pixel Enter key for the interaction prompt."""
from pathlib import Path
from PIL import Image,ImageDraw
out=Path(__file__).resolve().parents[2]/'assets/exploration/ui/enter_hint.png'
out.parent.mkdir(exist_ok=True)
im=Image.new('RGBA',(32,13));d=ImageDraw.Draw(im)
d.rectangle((1,1,30,10),fill='#101a2b',outline='#9fb7c9')
d.line((2,2,29,2),fill='#d8e2df');d.line((2,9,29,9),fill='#506780')
letters={'E':['111','100','110','100','111'],'N':['101','111','111','111','101'],
         'T':['111','010','010','010','010'],'R':['110','101','110','101','101']}
for i,ch in enumerate('ENTER'):
 for yy,row in enumerate(letters[ch]):
  for xx,v in enumerate(row):
   if v=='1':d.point((3+i*4+xx,4+yy),fill='#e8e2ce')
d.line((27,4,27,6),fill='#e8e2ce');d.line((24,6,27,6),fill='#e8e2ce')
d.point((25,5),fill='#e8e2ce');d.point((25,7),fill='#e8e2ce')
d.rectangle((14,11,17,11),fill='#9fb7c9');d.rectangle((15,12,16,12),fill='#9fb7c9')
im.save(out)
print(out)
