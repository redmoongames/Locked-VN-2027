"""Pixel tiles, photographic prints and the animated shadow for Hoshi's corridor."""

import math
import random

from PIL import Image, ImageDraw

GALLERY = "Locations/Hoshi-Corridor"
TILE = 16
WALLS = {
    "paper": ("#534850", "#605359", "#382f3b", "#796465"),
    "stained": ("#584652", "#705765", "#392c3f", "#927379"),
    "torn": ("#574153", "#79596b", "#382735", "#9d787f"),
    "exposed": ("#473140", "#765064", "#2c1f32", "#bc8c93"),
}
FLOORS = {
    "grain": ("#49323a", "#3b2932", "#62454d", "#8c5866"),
    "bleached": ("#59404c", "#45303d", "#7c5761", "#b9818b"),
}
PAPER = ("#251c27", "#60454b", "#987163", "#c5a180", "#e7c39a")
PRIVATE = ("#271c2b", "#654052", "#a6747b", "#d4a197", "#f0c2ae")
FLASH = ("#352030", "#895469", "#cb8d98", "#efbcb2", "#ffe4ca")


def wall_strip(style):
    """Four adjacent 16×32 faces, including continuous damage across their seams."""
    paper, pattern, shadow, plaster = WALLS[style]
    art = Image.new("RGBA", (4 * TILE, 2 * TILE), paper)
    draw = ImageDraw.Draw(art)
    rng = random.Random(style)
    for x in range(2, 64, 8):
        draw.line((x, 0, x, 25), fill=pattern)
        for y in (5, 15, 23):
            draw.line((x - 1, y + 1, x + 1, y - 1), fill=pattern)
    for y in range(26):
        for _ in range(5):
            x = rng.randrange(64)
            draw.point((x, y), fill=rng.choice((paper, pattern, shadow)))
    if style == "stained":
        draw.polygon(((2, 23), (12, 19), (20, 22), (32, 19), (36, 22), (40, 26), (4, 26)),
                     fill=shadow)
    if style in ("torn", "exposed"):
        tear = ((0, 10), (6, 8), (9, 5), (17, 7), (21, 3), (29, 6), (36, 4), (41, 8),
                (50, 7), (56, 12), (63, 10), (63, 18), (54, 18), (50, 23), (39, 20),
                (33, 24), (25, 18), (15, 20), (8, 16), (0, 18))
        draw.polygon(tear, fill=shadow)
        draw.polygon(tuple((x, y - 1) for x, y in tear), fill=plaster, outline=pattern)
        for x in range(-4, 64, 7):
            draw.line((x, 16, x + 9, 8), fill=pattern)
        if style == "exposed":
            for x, y in ((4, 7), (21, 13), (31, 4), (47, 10)):
                draw.rectangle((x, y, x + 12, y + 9), fill=pattern, outline=shadow)
                draw.line((x + 1, y + 5, x + 9, y + 1), fill=plaster, width=2)
    draw.rectangle((0, 26, 63, 31), fill=shadow)
    if style == "exposed":
        for left, right, y in ((0, 15, 26), (16, 29, 28), (30, 48, 25), (49, 63, 27)):
            draw.line((left, y, right, y), fill=pattern)
            draw.line((left, y + 2, right, y + 2), fill=paper)
    else:
        draw.line((0, 26, 63, 26), fill=pattern)
        draw.line((0, 29, 63, 29), fill=paper)
    return art


def floor_tile(style, variant):
    wood, shadow, edge, glint = FLOORS[style]
    art = Image.new("RGBA", (TILE, TILE), wood)
    draw = ImageDraw.Draw(art)
    rng = random.Random(variant)
    for y in range(0, TILE, 4):
        joint = (variant * 5 + y * 3) % TILE
        draw.line((0, y + 3, 15, y + 3), fill=shadow)
        draw.line((joint, y, joint, y + 2), fill=shadow)
        start = rng.randrange(12)
        draw.line((start, y, start + 3, y), fill=edge)
        for x in range((y + variant) % 4, TILE, 3 if style == "bleached" else 6):
            draw.point((x, y + rng.randrange(3)), fill=rng.choice((edge, glint)))
    return art


def terrain():
    tiles = []
    bands = {}
    for name in WALLS:
        strip = wall_strip(name)
        bands[name] = len(tiles)
        for course in range(2):
            for col in range(4):
                box = (col * TILE, course * TILE, (col + 1) * TILE, (course + 1) * TILE)
                tiles.append((f"{name}_{course}_{col}", strip.crop(box)))
    for name in FLOORS:
        bands[name] = len(tiles)
        tiles.extend((f"{name}_{i}", floor_tile(name, i)) for i in range(4))
    columns = 8
    art = Image.new("RGBA", (columns * TILE, (len(tiles) + columns - 1) // columns * TILE))
    for index, (_, tile) in enumerate(tiles):
        art.paste(tile, (index % columns * TILE, index // columns * TILE))
    metadata = {
        "type": "tileset", "name": "Hoshi corridor", "tilewidth": TILE, "tileheight": TILE,
        "columns": columns, "tilecount": len(tiles), "image": "terrain.png",
        "imagewidth": art.width, "imageheight": art.height,
        "tiles": [{"id": i, "properties": [{"name": "variant", "type": "string", "value": name}]}
                  for i, (name, _) in enumerate(tiles)],
    }
    return art, metadata, bands


def still_life(kind, size, palette, crop=0):
    ink, shadow, mid, light, white = palette
    art = Image.new("RGBA", (24, 16), shadow)
    draw = ImageDraw.Draw(art)
    if kind == "window":
        draw.rectangle((0, 0, 23, 12), fill=ink)
        draw.rectangle((7, 1, 16, 12), fill=mid)
        draw.rectangle((11, 1, 13, 12), fill=shadow)
        draw.line((6, 7, 17, 7), fill=shadow)
        draw.polygon(((2, 0), (8, 0), (6, 8), (8, 15), (3, 15)), fill=light)
        draw.polygon(((17, 0), (22, 0), (21, 15), (16, 15), (19, 9)), fill=mid)
        draw.line((0, 13, 23, 13), fill=ink)
    elif kind == "cups":
        draw.rectangle((0, 10, 23, 15), fill=ink)
        for x, y in ((5, 6), (13, 8)):
            draw.ellipse((x - 2, y + 4, x + 8, y + 7), fill=mid)
            draw.ellipse((x + 5, y + 1, x + 8, y + 4), outline=light)
            draw.rounded_rectangle((x, y, x + 5, y + 5), radius=1, fill=light)
            draw.line((x + 1, y, x + 4, y), fill=ink)
            draw.point((x, y + 2), fill=white)
    elif kind == "lamp":
        draw.polygon(((8, 3), (12, 3), (18, 15), (2, 15)), fill=mid)
        draw.line((10, 8, 10, 13), fill=white)
        draw.line((7, 13, 13, 13), fill=ink)
        draw.polygon(((8, 3), (12, 3), (14, 8), (6, 8)), fill=white)
        draw.polygon(((0, 14), (12, 13), (17, 11), (23, 12), (23, 15), (0, 15)), fill=ink)
        draw.line((12, 14, 18, 12, 23, 13), fill=light)
    else:
        # A textile macro with a diagonal folded seam. The source contains only fabric.
        draw.polygon(((0, 11), (7, 10), (14, 4), (23, 0), (23, 15), (0, 15)), fill=mid)
        draw.polygon(((0, 14), (9, 11), (14, 7), (19, 7), (23, 5), (23, 9), (16, 10),
                      (10, 14), (6, 15), (0, 15)), fill=light)
        draw.line((1, 15, 9, 13, 16, 8, 23, 7), fill=white, width=2)
        draw.line((8, 15, 13, 13, 23, 12), fill=ink)
        draw.line((0, 9, 6, 7, 11, 2, 19, 0), fill=ink)
        if crop:
            art = art.crop((4 + crop, 3, 23, 15))
    rng = random.Random(kind + str(crop))
    for _ in range(18):
        x, y = rng.randrange(art.width), rng.randrange(art.height)
        if art.getpixel((x, y))[:3] != tuple(bytes.fromhex(white[1:])):
            art.putpixel((x, y), tuple(bytes.fromhex(rng.choice((mid, light))[1:])) + (255,))
    return art.resize(size, Image.Resampling.NEAREST)


def framed(kind, palette, size=(32, 16), crop=0, damaged=False):
    w, h = size
    art = Image.new("RGBA", size)
    draw = ImageDraw.Draw(art)
    x = 4 if w == 32 else 1
    draw.rectangle((x + 1, 2, w - x, h - 1), fill="#231c26")
    draw.rectangle((x, 1, w - x - 1, h - 3), fill="#987068" if damaged else "#99745f",
                   outline="#342632")
    draw.line((x + 2, 2, w - x - 3, 2), fill="#c99982")
    art.paste(still_life(kind, (w - 2 * x - 4, h - 7), palette, crop), (x + 2, 4))
    if damaged:
        draw.rectangle((x + 2, 4, x + 5, 6), fill="#231724")
        draw.rectangle((w - x - 6, h - 7, w - x - 3, h - 4), fill="#231724")
    return art


def contact_sheet(afterimage=False):
    art = Image.new("RGBA", (48, 32))
    draw = ImageDraw.Draw(art)
    placements = ((2, 7), (10, 3), (22, 9), (35, 2), (31, 14)) if afterimage else (
        (2, 11), (9, 2), (21, 6), (32, 4), (33, 15))
    for index, (x, y) in enumerate(placements):
        w, h = (13, 12) if index < 3 else (14, 13)
        if afterimage:
            draw.rectangle((x - 2, y - 2, x + w - 3, y + h - 3), outline="#c76e93")
        draw.rectangle((x + 1, y + 1, x + w, y + h), fill="#2c1d2c")
        draw.rectangle((x, y, x + w - 1, y + h - 1), fill="#f3c4ae" if afterimage else "#bc908d")
        palette = FLASH if afterimage or index > 2 else PRIVATE
        art.paste(still_life("cloth", (w - 2, h - 3), palette, index % 4), (x + 1, y + 1))
        draw.rectangle((x + 1, y + 1, x + 3, y + 2), fill="#322136")
        if index % 2:
            draw.line((x + 5, y, x + 8, y), fill="#ffe4ca")
    return art


def wall_objects():
    variants = {
        "window": framed("window", PAPER),
        "cups": framed("cups", PAPER, (16, 16)),
        "lamp": framed("lamp", PAPER),
        "folds": framed("cloth", PRIVATE),
        "crop": framed("cloth", PRIVATE, crop=2, damaged=True),
        "flash": framed("cloth", FLASH, crop=4, damaged=True),
        "copies": contact_sheet(),
        "afterimage": contact_sheet(afterimage=True),
    }
    images, views = {}, {}
    for label, art in variants.items():
        path = f"{GALLERY}/wall_objects/{label}.png"
        images[path] = art
        views[label] = {"size": list(art.size), "footprint": [art.width // TILE, art.height // TILE],
                        "frames": 1, "sprite": path}
    return images, {"hoshi_gallery_photo": {"name": "Фотографии Хоши", "views": views}}


def tendril_sheet():
    """Eight unbroken poses with a fixed centre at the right-hand contact point."""
    width, height, count = 96, 24, 8
    sheet = Image.new("RGBA", (width * count, height))
    for frame in range(count):
        art = Image.new("RGBA", (width, height))
        draw = ImageDraw.Draw(art)
        wave = frame * math.tau / count
        for x in range(width):
            t = x / (width - 1)
            centre = 12 + round((1 - t) * (4 * math.sin(t * 11 - wave)
                                            + 3 * math.sin(t * 15 + wave)))
            radius = round(8 * (1 - t) ** .82)
            draw.line((x, centre - radius, x, centre + radius), fill="#140e23")
            if radius >= 2:
                draw.line((x, centre - radius + 1, x, centre + radius - 1), fill="#291a36")
            if x > 23 and radius > 0:
                draw.point((x, centre - radius + 1), fill="#583451")
            if x > 43 and x % 9 < 5:
                draw.point((x, centre - radius), fill="#7c4c67")
            if x > 28 and radius >= 2 and (x + 2 * frame) % 12 < 3:
                draw.point((x, centre + 1), fill="#442744")
            if x > 30 and radius >= 3 and (x + frame) % 13 < 4:
                draw.point((x, centre + radius - 1), fill="#392340")
        draw.point((width - 2, height // 2), fill="#68445f")
        alpha = art.getchannel("A")
        for x in range(36):
            column = alpha.crop((x, 0, x + 1, height))
            alpha.paste(column.point(lambda opacity: opacity * x // 36), (x, 0))
        art.putalpha(alpha)
        sheet.paste(art, (frame * width, 0))
    return sheet
