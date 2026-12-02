#!/usr/bin/env python3
"""Build monster body and eye layers, including combat poses for both tiers."""

from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter


ART = Path(__file__).resolve().parents[2] / "assets/exploration/monsters"
CELL = 64
PATROL_FRAMES = 8
MONSTERS = ("crawler", "two_headed", "wisp", "horned_beast", "blob", "lurker",
            "spider", "serpent", "bat", "antler_figure", "braid", "sleeves")
BODY_COLOR = (13, 11, 12, 255)
EYE_COLORS = {(122, 31, 31), (224, 66, 63)}
LEGENDARY_RED = (224, 66, 63)
MATERIALS = {
    # Rim, hit highlight, recoil body width, recoil body height.
    "crawler": ((66, 86, 109), (190, 218, 241), 1.07, .72),
    "two_headed": ((106, 66, 85), (236, 182, 199), .94, .81),
    "wisp": ((87, 67, 117), (214, 190, 237), .88, .76),
    "horned_beast": ((87, 67, 117), (214, 190, 237), .99, .87),
    "blob": ((87, 67, 117), (214, 190, 237), 1.08, .74),
    "lurker": ((87, 67, 117), (214, 190, 237), 1.04, .76),
    "spider": ((106, 66, 85), (236, 182, 199), 1.05, .75),
    "serpent": ((66, 86, 109), (190, 218, 241), .94, .84),
    "bat": ((87, 67, 117), (214, 190, 237), .99, .87),
    "antler_figure": ((87, 67, 117), (214, 190, 237), .99, .87),
    "braid": ((87, 67, 117), (214, 190, 237), .94, .81),
    "sleeves": ((106, 66, 85), (236, 182, 199), .94, .81),
}


def solid_mask(mask, color):
    tint = Image.new("RGBA", (CELL, CELL), color)
    tint.putalpha(mask)
    return tint


def rim(sprite, color, size=3, opacity=255):
    mask = sprite.getchannel("A")
    occupied = mask.point(lambda value: 255 if value else 0)
    edge = ImageChops.subtract(mask.filter(ImageFilter.MaxFilter(size)), occupied)
    edge = edge.point(lambda value: value * opacity // 255)
    image = solid_mask(edge, color)
    image.alpha_composite(sprite)
    return image


def squash(sprite, width, height, bounds=None):
    bounds = bounds or sprite.getbbox()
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


def split_eyes(sprite):
    body = sprite.copy()
    eyes = Image.new("RGBA", sprite.size)
    for y in range(sprite.height):
        for x in range(sprite.width):
            pixel = sprite.getpixel((x, y))
            if pixel[3] and pixel[:3] in EYE_COLORS:
                body.putpixel((x, y), (*BODY_COLOR[:3], pixel[3]))
                eyes.putpixel((x, y), pixel)
    return body, eyes


def punch_eye_holes(body, eyes):
    result = body.copy()
    occupied = eyes.getchannel("A").point(lambda value: 255 if value else 0)
    result.putalpha(ImageChops.subtract(body.getchannel("A"), occupied))
    return result


def reaction_frames(frames, edge, glint, recoil_width, recoil_height):
    initial, middle, braced = frames[0], frames[2], frames[4]
    contact = tint(squash(initial, 1.03, .97), glint, .69)
    d = ImageDraw.Draw(contact)
    for (x,y), (end_x,end_y) in (((9,22),(3,17)), ((53,22),(59,16)), ((55,42),(61,44)),
                                ((11,45),(4,47)), ((30,8),(31,3))):
        d.line((x,y,end_x,end_y), fill=(*glint,240), width=2)
    d.rectangle((6,32,8,33), fill=(*glint,200))
    d.rectangle((58,31,60,32), fill=(*glint,200))

    recoil = tint(squash(middle,recoil_width,recoil_height),edge,.55)
    d = ImageDraw.Draw(recoil)
    for x,y in ((8,48),(16,28),(51,31),(56,48)):
        d.rectangle((x,y,x+1,y+1),fill=(*glint,205))

    settle = squash(braced,1.015,.95)
    d = ImageDraw.Draw(settle)
    d.point((7,52), fill=(*glint,190))
    d.line((53,52,55,52), fill=(*glint,165))

    down = tint(squash(initial,1.04,.22),edge,.24)
    d = ImageDraw.Draw(down)
    base = initial.getbbox()[3]
    d.line((23,base-3,26,base-3),fill=(*glint,185),width=2)
    d.line((39,base-4,41,base-4),fill=(*glint,171),width=2)
    rising = tint(squash(braced,.92,.62),edge,.35)
    d = ImageDraw.Draw(rising)
    for x,height in ((17,4),(25,7),(41,6),(49,3)):
        d.line((x,base-3,x,base-3-height),fill=(*edge,200))
    return contact, recoil, settle, down, rising


def reaction_eyes(bodies, eyes, recoil_width, recoil_height):
    def pose(i, w, h):
        return squash(eyes[i], w, h, bodies[i].getbbox())
    return (pose(0, 1.03, .97), pose(2, recoil_width, recoil_height), pose(4, 1.015, .95),
            Image.new("RGBA", (CELL, CELL)), pose(4, .92, .62))


def serpent_poses(first):
    # Interpolate a trail from the existing low silhouette to an upright coil.
    low = ((7, 37), (15, 42), (23, 45), (34, 41), (44, 35), (54, 29))
    high = ((15, 48), (35, 48), (40, 45), (27, 38), (29, 27), (42, 18))
    head = first.crop((46, 18, 63, 39))
    poses = [first]
    for i in range(1, 6):
        t = i / 5
        points = [(round(a + (c - a) * t), round(b + (d - b) * t)) for (a, b), (c, d) in zip(low, high)]
        sprite = Image.new("RGBA", (CELL, CELL))
        draw = ImageDraw.Draw(sprite)
        draw.line(points, fill=BODY_COLOR, width=9, joint="curve")
        for x, y in points[:-1]:
            draw.ellipse((x-4, y-4, x+4, y+4), fill=BODY_COLOR)
        x, y = points[-1]
        sprite.alpha_composite(head, (x-8, y-10))
        poses.append(sprite)
    return zip(*(split_eyes(pose) for pose in poses))


def write_combat_atlas(name, bodies, eyes):
    body_sheet = Image.new("RGBA", (len(bodies)*CELL, 2*CELL))
    eye_sheet = Image.new("RGBA", body_sheet.size)
    for i, (body, eye) in enumerate(zip(bodies, eyes, strict=True)):
        body_sheet.paste(punch_eye_holes(body, eye), (i*CELL, 0))
        body_sheet.paste(punch_eye_holes(rim(body, LEGENDARY_RED, size=3), eye), (i*CELL, CELL))
        eye_sheet.paste(eye, (i*CELL, 0))
        eye_sheet.paste(eye, (i*CELL, CELL))
    body_sheet.save(ART / f"{name}_corridor.png", optimize=True)
    eye_sheet.save(ART / f"{name}_corridor_eyes.png", optimize=True)


def main():
    for name in MONSTERS:
        with Image.open(ART / f"{name}.png") as source:
            original = source.convert("RGBA")
        body, eyes = split_eyes(original)
        punch_eye_holes(body, eyes).save(ART / f"{name}_body.png", optimize=True)
        eyes.save(ART / f"{name}_eyes.png", optimize=True)
        if name not in MATERIALS:
            continue
        edge, glint, width, height = MATERIALS[name]
        small = name in {"braid", "sleeves"}
        def patrol(atlas, row=0):
            if not small:
                return [atlas.crop((i*CELL, 0, (i+1)*CELL, CELL)) for i in range(PATROL_FRAMES)]
            frames = []
            for i in range(PATROL_FRAMES):
                source = atlas.crop((i*16, row*32, (i+1)*16, (row+1)*32))
                frame = Image.new("RGBA", (CELL, CELL))
                frame.paste(source.resize((32, 64), Image.Resampling.NEAREST), (16, 0))
                frames.append(frame)
            return frames
        bodies, eye_poses = patrol(body), patrol(eyes)
        bodies.extend(reaction_frames(bodies, edge, glint, width, height))
        eye_poses.extend(reaction_eyes(bodies, eye_poses, width, height))
        if name == "lurker":
            shadow = squash(bodies[0], 1.06, .25)
            awakened = Image.new("RGBA", (CELL, CELL))
            eyes = ImageDraw.Draw(awakened)
            for x in (23, 40):
                eyes.rectangle((x, 50, x + 5, 51), fill=(224, 66, 63, 255))
            bodies.extend((shadow, shadow))
            eye_poses.extend((Image.new("RGBA", (CELL, CELL)), awakened))
        if name == "serpent":
            standing_bodies, standing_eyes = serpent_poses(patrol(original)[0])
            bodies.extend(standing_bodies)
            eye_poses.extend(standing_eyes)
        if small:
            bodies.extend(patrol(body, 1))
            eye_poses.extend(patrol(eyes, 1))
        write_combat_atlas(name, bodies, eye_poses)


if __name__ == "__main__":
    main()
