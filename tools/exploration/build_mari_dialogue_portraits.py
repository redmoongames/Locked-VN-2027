#!/usr/bin/env python3
"""Extract exact existing Marie dialogue poses into the game's 144px cells."""
from pathlib import Path
from PIL import Image

root=Path(__file__).resolve().parents[2]
src=Path(__file__).with_name('sources')/'mari-dialogue-sheet.png'
out=root/'assets/Visual-Novel/Legacy/mari/game-portraits'
out.mkdir(parents=True,exist_ok=True)
sheet=Image.open(src).convert('RGBA')
assert sheet.size==(1536,1024)
for column,row,name in [(0,0,'cards'),(1,1,'crossed-arms'),(0,1,'thinking')]:
    cell=sheet.crop((column*512,row*512,(column+1)*512,(row+1)*512))
    cell.putalpha(cell.getchannel('A').point(lambda a:255 if a>=220 else 0))
    cell=cell.resize((128,128),Image.Resampling.NEAREST)
    frame=Image.new('RGBA',(144,144));frame.paste(cell,(8,8))
    frame.save(out/(name+'.png'))
print('Extracted 3 Marie poses without changing the source sheet')
