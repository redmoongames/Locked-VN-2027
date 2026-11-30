#!/usr/bin/env python3
"""Extend the three corridor patrol atlases with contact, recoil and recovery art."""

from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter


ART = Path(__file__).resolve().parents[2] / "assets/exploration/monsters"
CELL = 64
PATROL_FRAMES = 8
MATERIALS = {
    # Rim, hit highlight, recoil body width, recoil body height.
    "crawler": ((66, 86, 109), (190, 218, 241), 1.07, .72),
    "two_headed": ((106, 66, 85), (236, 182, 199), .94, .81),
    "horned_beast": ((87, 67, 117), (214, 190, 237), .99, .87),
}


def solid_mask(mask, color):
    tint = Image.new("RGBA", (CELL, CELL), color)
    tint.putalpha(mask)
    return tint


def rim(sprite, color, size=3, opacity=255):
    mask = sprite.getchannel("A")
    edge = ImageChops.subtract(mask.filter(ImageFilter.MaxFilter(size)), mask)
    edge = edge.point(lambda value: value * opacity // 255)
    image = solid_mask(edge, color)
    image.alpha_composite(sprite)
    return image


def squash(sprite, width, height):
    bounds = sprite.getbbox()
    left, top, right, bottom = bounds
    scaled = sprite.crop(bounds).resize((round((right-left)*width), round((bottom-top)*height)),
                                        Image.Resampling.NEAREST)
    new_left = round(32 + (left-32)*width)
    image = Image.new("RGBA", (CELL, CELL))
    image.alpha_composite(scaled, (new_left, bottom-scaled.height))
    return image


def tint(sprite, color, amount):
    result = Image.blend(sprite, solid_mask(sprite.getchannel("A"), color), amount)
    return result


def reaction_frames(frames, edge, glint, recoil_width, recoil_height):
    initial, middle, braced = frames[0], frames[2], frames[4]
    contact = rim(tint(squash(initial, 1.03, .97), glint, .69), glint, size=5, opacity=205)
    d = ImageDraw.Draw(contact)
    for (x,y), (end_x,end_y) in (((9,22),(3,17)), ((53,22),(59,16)), ((55,42),(61,44)),
                                ((11,45),(4,47)), ((30,8),(31,3))):
        d.line((x,y,end_x,end_y), fill=(*glint,240), width=2)
    d.rectangle((6,32,8,33), fill=(*glint,200))
    d.rectangle((58,31,60,32), fill=(*glint,200))

    recoil = rim(tint(squash(middle,recoil_width,recoil_height),edge,.55), glint, opacity=130)
    d = ImageDraw.Draw(recoil)
    for x,y in ((8,48),(16,28),(51,31),(56,48)):
        d.rectangle((x,y,x+1,y+1),fill=(*glint,205))

    settle = rim(squash(braced,1.015,.95),edge)
    d = ImageDraw.Draw(settle)
    d.point((7,52), fill=(*glint,190))
    d.line((53,52,55,52), fill=(*glint,165))

    down = rim(tint(squash(initial,1.04,.22),edge,.24),edge,size=5)
    d = ImageDraw.Draw(down)
    base = initial.getbbox()[3]
    d.line((23,base-3,26,base-3),fill=(*glint,185),width=2)
    d.line((39,base-4,41,base-4),fill=(*glint,171),width=2)
    rising = rim(tint(squash(braced,.92,.62),edge,.35), glint, opacity=175)
    d = ImageDraw.Draw(rising)
    for x,height in ((17,4),(25,7),(41,6),(49,3)):
        d.line((x,base-3,x,base-3-height),fill=(*edge,200))
    return contact, recoil, settle, down, rising


def main():
    for name,(edge,glint,width,height) in MATERIALS.items():
        with Image.open(ART / f"{name}.png") as source:
            original = source.convert("RGBA")
        frames = [original.crop((i*CELL,0,(i+1)*CELL,CELL)) for i in range(PATROL_FRAMES)]
        patrol = [rim(frame,edge,opacity=210) for frame in frames]
        all_frames = (*patrol, *reaction_frames(frames,edge,glint,width,height))
        atlas = Image.new("RGBA",(len(all_frames)*CELL,CELL))
        for i,frame in enumerate(all_frames):
            atlas.paste(frame,(i*CELL,0))
        atlas.save(ART / f"{name}_corridor.png", optimize=True)


if __name__ == "__main__":
    main()
