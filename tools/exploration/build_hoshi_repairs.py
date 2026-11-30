#!/usr/bin/env python3
"""Draw native repair frames and place them in the existing mansion map."""

import json
from pathlib import Path
from random import Random

from PIL import Image, ImageDraw

EXPLORATION = Path(__file__).resolve().parents[2] / "assets" / "exploration"
ROOM = EXPLORATION / "rooms" / "mansion_props_320.tmj"
OUTPUT = EXPLORATION / "hoshi_repairs"
FLOOR_SIZE = (84, 49)
BED_SIZE = (55, 67)
LANTERN_SIZE = (25, 30)
WINDOW_SIZE = (64, 48)
MOONLIGHT_SIZE = (100, 106)
NORTH_WALL_SIZE = (208, 48)
BED_FRAME_READY = 15
BED_LAST_FRAME = 32
WINDOW_LAST_FRAME = 39
SHADE_DOWN_FRAME = 29


def pixels(size):
    return Image.new("RGBA", size)


def wood(draw, points, grain, shade="#685446", edge="#443833"):
    draw.polygon(points, fill=shade)
    draw.line(grain, fill="#a17e5f")
    draw.line((points[-1], points[-2]), fill=edge)


def dust(draw, x, y, age, seed, count):
    if not 0 <= age < 7:
        return
    rng = Random(seed)
    for i in range(count):
        vx = rng.uniform(-2.2, 2.2)
        arc = rng.uniform(1.7, 3.8)
        px = x + round(vx * (age + 1))
        py = y - round(arc * age - .42 * age * age)
        alpha = (202 if i % 3 == 0 else 156) - age * 23
        fill = (202, 168, 126, alpha)
        if age < 3 and i % 3 == 0:
            draw.line((px, py, px + 1, py + 1), fill=fill)
        else:
            draw.point((px, py), fill=fill)


def floor_frame(frame):
    img = pixels(FLOOR_SIZE)
    draw = ImageDraw.Draw(img)
    edge = [(6, 8), (20, 8), (23, 5), (46, 5), (48, 9), (61, 9), (60, 14), (74, 14),
            (71, 23), (65, 24), (63, 29), (56, 30), (57, 34), (32, 34), (28, 38), (17, 38),
            (18, 33), (8, 33), (7, 28), (3, 25), (7, 21)]
    draw.polygon([(x + 2, y + 2) for x, y in edge], fill=(11, 17, 18, 142))
    draw.polygon(edge, fill="#4c4039")
    draw.polygon([(x + (1 if x < 36 else -1), y + (1 if y < 22 else -1)) for x, y in edge], fill="#0c1215")
    for x, y0, y1 in [(15, 10, 32), (33, 8, 32), (53, 12, 29)]:
        draw.line((x, y0, x + 2, y1), fill="#242829", width=3)
        draw.line((x + 1, y0 + 1, x + 3, y1 - 2), fill="#383131")
    for x, y in [(8, 9), (24, 6), (43, 7), (54, 11), (63, 15), (10, 31), (19, 36), (49, 32)]:
        draw.line((x, y, x + 4, y), fill="#806452")
        draw.point((x, y + 1), fill="#6b4c3f")
    if frame < 4:
        shift = frame * 3
        wood(draw, [(1 - shift, 11 - shift), (23 - shift, 22 - shift), (24 - shift, 26 - shift),
                    (1 - shift, 15 - shift)], (2 - shift, 12 - shift, 22 - shift, 23 - shift))
        wood(draw, [(46 + shift, 39 + shift), (72 + shift, 33 + shift), (74 + shift, 37 + shift),
                    (47 + shift, 43 + shift)], (47 + shift, 39 + shift, 71 + shift, 34 + shift))
    rows = (5, 10, 15, 20, 25, 30, 35, 39)
    shades = ("#594d40", "#544f44", "#62564a", "#4e4b40", "#605446", "#514d43", "#494039")
    if frame >= 5:
        patch = pixels(FLOOR_SIZE)
        boards = ImageDraw.Draw(patch)
        placed = min(len(shades), frame - 4)
        for i in range(placed):
            top, bottom = rows[i], rows[i + 1] - 1
            boards.rectangle((0, top, 79, bottom), fill=shades[i])
            boards.line((0, top, 79, top), fill="#6b6053")
            boards.line((0, bottom, 79, bottom), fill="#393834")
            for x in range(7 + i % 3 * 3, 73, 15):
                boards.line((x, top + 2, x + 4, top + 2), fill="#4d4438")
        outline = Image.new("L", FLOOR_SIZE)
        ImageDraw.Draw(outline).polygon(edge, fill=255)
        img.paste(patch.crop((0, 0, img.width, rows[placed])), (0, 0),
                  outline.crop((0, 0, img.width, rows[placed])))
    if frame < 13:
        dust(draw, 29, 22, frame - 4, 25, 8)
        dust(draw, 49, 31, frame - 8, 27, 8)
    else:
        for x, y in [(11, 11), (46, 16), (50, 26), (24, 32)]:
            draw.point((x, y), fill="#353431")
    return img


def bed_mattress():
    mattress = pixels((24, 30))
    d = ImageDraw.Draw(mattress)
    d.rounded_rectangle((0, 0, 23, 29), radius=3, fill="#a49983", outline="#5f564e")
    d.rounded_rectangle((1, 0, 22, 26), radius=3, fill="#b9ad93", outline="#e0cfac")
    d.line((2, 27, 21, 27), fill="#776e5f")
    for pos in (4, 10, 16):
        d.line((pos, 28, pos + 1, 28), fill="#c4b397")
    return mattress


def bed_cover():
    cover = pixels((24, 25))
    draw = ImageDraw.Draw(cover)
    draw.rounded_rectangle((0, 0, 23, 24), radius=2, fill="#435c60", outline="#32474c")
    draw.line((1, 1, 22, 1), fill="#788b86")
    draw.line([(2, 6), (17, 6), (21, 9)], fill="#526e70")
    draw.rectangle((1, 14, 22, 22), fill="#6c454d")
    draw.line((2, 15, 21, 15), fill="#9c6770")
    draw.line((2, 20, 21, 20), fill="#9b7468")
    for x in range(3, 22, 3):
        draw.point((x, 22), fill="#ad9276")
    return cover


def bed_frame(original, frame):
    img = pixels(BED_SIZE)
    x, y = 12, 13
    skeleton = pixels((34, 51))
    draw = ImageDraw.Draw(skeleton)
    skeleton.alpha_composite(original.crop((0, 0, 31, 12)))
    if frame < 4:
        draw.polygon([(13, 0), (31, 0), (31, 11), (21, 11), (19, 8), (16, 8), (16, 5), (13, 4)],
                     fill=(0, 0, 0, 0))
        draw.line([(12, 3), (15, 4), (16, 8), (19, 8), (22, 12), (28, 12)], fill="#a47a57")
        draw.line([(2, 10), (13, 10), (17, 13), (22, 13)], fill="#664638", width=3)
    else:
        draw.rectangle((4, 10, 26, 15), fill="#4a312e")
        draw.line((4, 11, 26, 11), fill="#77503d")
        draw.line((7, 14, 24, 14), fill="#573b32")
    draw.polygon([(4, 16), (26, 16), (27, 42), (5, 44)], fill=(12, 15, 16, 147))
    if frame < 7:
        for n, (row, end, skew) in enumerate([(18, 26, -1), (25, 15, 1), (38, 25, 2)]):
            wood(draw, [(5, row), (end, row + skew), (end - 1, row + skew + 2), (5, row + 2)],
                 (6, row, end - 2, row + skew), shade=("#6e594b", "#675143", "#695345")[n])
        draw.line([(3, 13), (3, 25), (5, 30), (4, 41)], fill="#624939", width=3)
        draw.line([(27, 11), (26, 21)], fill="#6b4a38", width=3)
        draw.line([(30, 29), (26, 36), (24, 41)], fill="#79553e", width=3)
        wood(draw, [(6, 42), (29, 46), (29, 49), (5, 46)], (7, 42, 27, 46), shade="#5b4237")
        if frame < 4:
            draw.line([(26, 3), (30, 5), (32, 11)], fill="#6e4a36", width=3)
    else:
        draw.line((3, 13, 3, 44), fill="#4f382e", width=3)
        draw.line((27, 13, 27, 44), fill="#533c30", width=3)
        draw.line((3, 14, 3, 44), fill="#93694d")
        draw.line((27, 14, 27, 44), fill="#7d573f")
        for i, row in enumerate((16, 21, 26, 31, 36, 41)):
            if frame < 8 + i:
                continue
            drop = 1 if frame == 8 + i else 0
            row -= drop
            draw.rectangle((5, row, 25, row + 2), fill=("#765d4c", "#685245")[i % 2])
            draw.line((6, row, 24, row), fill="#90715a")
            draw.point((24, row + 1), fill="#4e3e39")
        skeleton.alpha_composite(original.crop((0, 38, 31, 49)), (0, 38))
    img.alpha_composite(skeleton, (x, y))

    if frame > BED_FRAME_READY:
        # The three bedding pieces stay separable until their final contact frame.
        mattress = bed_mattress()
        lift = (8, 5, 2, 0)[min(frame - 16, 3)]
        if frame == 19:
            mattress = mattress.resize((25, 28), Image.Resampling.NEAREST)
        img.alpha_composite(mattress, (x + 4, y + 14 - lift + (frame == 19)))
        if frame >= 21:
            cover = bed_cover()
            top = max(0, 21 - (frame - 21) * 5)
            img.alpha_composite(cover.crop((0, top, 24, 25)), (x + 4, y + 19 + top))
        if frame >= 26:
            pillow = original.crop((6, 12, 25, 23))
            img.alpha_composite(pillow, (x + 6 + max(0, 30 - frame) * 2, y + 13 - max(0, 29 - frame)))
        img.alpha_composite(original.crop((0, 43, 31, 49)), (x, y + 43))

    d = ImageDraw.Draw(img)
    dust(d, 32, 27, frame - 4, 19, 9)
    if frame < BED_FRAME_READY:
        dust(d, 29, 50, frame - 10, 48, 10)
    dust(d, 19, 42, frame - 19, 74, 6)
    return img


def lantern_frame(frame):
    img = pixels(LANTERN_SIZE)
    draw = ImageDraw.Draw(img)
    x, y = 7, 8
    draw.ellipse((x - 3, y + 15, x + 13, y + 18), fill=(16, 18, 19, 150))
    draw.rounded_rectangle((x, y + 11, x + 10, y + 16), radius=2, fill="#634739", outline="#362b28")
    draw.line((x + 2, y + 13, x + 8, y + 13), fill="#936a4e")
    draw.line((x + 5, y + 12, x + 5, y + 8), fill="#524231")
    if frame < 3:
        draw.line([(x + 1, y + 11), (x, y + 7), (x + 2, y + 4), (x + 4, y + 7),
                   (x + 3, y + 9), (x + 6, y + 11)], fill="#789092")
        draw.line([(x + 9, y + 11), (x + 9, y + 8), (x + 6, y + 6)], fill="#5a7176")
    elif frame < 5:
        draw.line((x + 10, y + 3, x + 14, y + 6 - (frame - 3) * 2), fill="#849394")
        draw.point((x + 13, y + 9), fill="#6d7e81")
    else:
        lift = max(0, 7 - frame) * 2
        glass = (x + 1, y + 3 - lift, x + 9, y + 12 - lift)
        draw.rounded_rectangle(glass, radius=2, fill="#3d5158" if frame < 8 else "#ae6836",
                               outline="#87989b" if frame < 8 else "#c69965")
        draw.line((x + 2, y + 5 - lift, x + 2, y + 9 - lift), fill="#a2a19a")
        if frame >= 8:
            flame = (2, 4, 3, 5, 4, 4)[frame - 8]
            draw.line((x + 5, y + 10, x + 5, y + 10 - flame), fill="#ffb34e", width=2)
            draw.point((x + 5, y + 9), fill="#ffdf8a")
        draw.line((x + 3, y + 2 - lift, x + 7, y + 2 - lift), fill="#665040")
    if frame in (8, 9):
        draw.point((x + 5 + frame - 8, y - 1), fill="#e6a862")
        draw.point((x + 8, y + 1), fill="#bd7547")
    return img


def north_wall():
    wall = pixels(NORTH_WALL_SIZE)
    draw = ImageDraw.Draw(wall)
    w, _ = wall.size
    draw.rectangle((0, 0, w - 1, 47), fill="#343845")
    draw.rectangle((0, 0, w - 1, 3), fill="#1d202a")
    draw.line((0, 3, w - 1, 3), fill="#55596a")
    draw.rectangle((0, 4, w - 1, 6), fill="#2a2d37")
    rng = Random(82)
    for _ in range(95):
        x, y = rng.randrange(3, w - 7), rng.randrange(8, 34)
        draw.line((x, y, x + rng.randrange(1, 6), y), fill=rng.choice(("#373b47", "#303441", "#3e414d")))
    for x, y in ((27, 11), (69, 16), (119, 8), (190, 15)):
        draw.line([(x, y), (x + 2, y + 3), (x + 1, y + 5), (x + 5, y + 8)], fill="#282d38")
        draw.line((x + 2, y + 3, x + 5, y + 2), fill="#282d38")
    draw.polygon([(143, 17), (156, 17), (160, 23), (156, 32), (145, 34), (132, 31), (137, 25)], fill="#313942")
    draw.rectangle((0, 35, w - 1, 46), fill="#333440")
    draw.line((0, 35, w - 1, 35), fill="#54586a")
    draw.line((0, 36, w - 1, 36), fill="#272a35")
    for x in range(3, w, 24):
        draw.line((x, 38, x, 45), fill="#292c37")
        draw.line((x + 1, 39, x + 1, 44), fill="#414455")
    draw.line((0, 46, w - 1, 46), fill="#4c5161")
    draw.line((0, 47, w - 1, 47), fill="#232b31")
    for x in (0, w - 2):
        draw.rectangle((x, 3, x + 1, 46), fill="#282c36")
    return wall


def curtain_panel(width):
    cloth = pixels((width, 33))
    draw = ImageDraw.Draw(cloth)
    draw.polygon([(1, 0), (width - 1, 0), (width - 2, 8), (width - 1, 20), (width - 1, 31),
                  (width - 4, 32), (0, 31), (0, 19), (1, 8)], fill="#3e5157")
    for x in range(2, width - 1, 3):
        shift = int(x > width / 2)
        draw.line([(x, 1), (x - shift, 13), (x, 25), (x, 30)], fill="#536972")
        draw.line([(x - 1, 3), (x - 1, 18), (x - 1, 31)], fill="#303d46")
    draw.line((1, 30, width - 2, 30), fill="#596e71")
    for x, y in ((3, 26), (4, 28), (5, 30)):
        draw.point((x, y), fill="#a29478")
    return cloth


def shade_opening(frame):
    return max(0, frame - SHADE_DOWN_FRAME) / (WINDOW_LAST_FRAME - SHADE_DOWN_FRAME)


def window_frame(frame):
    img = pixels(WINDOW_SIZE)
    draw = ImageDraw.Draw(img)
    draw.rectangle((11, 5, 53, 43), fill=(15, 17, 26, 150))
    draw.rectangle((12, 6, 51, 42), fill="#5b493e", outline="#29292d")
    draw.line((13, 6, 50, 6), fill="#947a60")
    draw.rectangle((15, 9, 48, 38), fill="#15202b", outline="#403d40")
    for left, right, restored_at in ((16, 30, 12), (33, 47, 14)):
        if frame >= restored_at:
            draw.rectangle((left, 10, right, 37), fill="#294252")
            draw.rectangle((left + 1, 10, right, 22), fill="#36576a")
            draw.line((left + 1, 11, left + 1, 35), fill="#56798a")
            draw.line((left + 2, 33, right - 1, 33), fill="#304d5e")
        else:
            draw.polygon([(left, 10), (right, 10), (right - 3, 14), (right - 5, 13), (left, 21)], fill="#344f5b")
            draw.line([(left, 20), (right - 5, 13), (right - 3, 14), (right, 10)], fill="#688590")
            draw.polygon([(left, 37), (left, 30), (left + 5, 34), (left + 8, 32), (right, 37)], fill="#294451")
            draw.line([(left, 30), (left + 5, 34), (left + 8, 32)], fill="#527583")
    if frame >= 14:
        draw.ellipse((41, 12, 45, 16), fill="#9dbac8")
        draw.line((31, 9, 31, 38), fill="#735d4d", width=2)
        draw.line((15, 23, 48, 23), fill="#735d4d", width=2)
    else:
        draw.line((31, 9, 31, 18), fill="#735d4d", width=2)
        draw.line((32, 24, 31, 38), fill="#624f44", width=2)
        draw.line((15, 23, 25, 23), fill="#694f3f", width=2)
        draw.line((39, 22, 48, 23), fill="#694f3f", width=2)
    draw.rectangle((9, 40, 54, 43), fill="#5b4b42", outline="#3a3435")
    draw.line((10, 40, 53, 40), fill="#8c7460")
    if frame < 15:
        draw.polygon([(9, 6), (14, 6), (13, 12), (14, 17), (11, 15), (10, 19), (9, 15)], fill="#465a63")
        draw.line((10, 7, 10, 14), fill="#667a80")
    else:
        hem = 11 + round(26 * (1 - shade_opening(frame)))
        draw.rectangle((16, 9, 47, hem), fill="#777866", outline="#515546")
        draw.line((17, 11, 46, 11), fill="#8b8b73")
        for y in range(14, hem - 1, 4):
            draw.line((18, y, 46, y), fill="#707361")
        draw.line((16, hem, 47, hem), fill="#aaa288", width=2)
        draw.line((15, 8, 48, 8), fill="#564e42", width=2)
        draw.line((45, 10, 45, 30), fill="#aaa186")
        draw.point((45, 30), fill="#c4b698")
        draw.line((7, 5, 56, 5), fill="#685045", width=2)
        draw.point((6, 5), fill="#9b7d60")
        draw.point((57, 5), fill="#9b7d60")

        widths = (24, 22, 20, 17, 14, 11, 9, 7, 7)
        width = widths[min(max(frame - 21, 0), len(widths) - 1)]
        panel = curtain_panel(width)
        for right, start in ((False, 15), (True, 17)):
            height = min(33, max(0, (frame - start) * 9))
            if not height:
                continue
            cloth = panel.crop((0, 0, width, height))
            if right:
                cloth = cloth.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
            img.alpha_composite(cloth, (56 - width if right else 8, 6))
        draw = ImageDraw.Draw(img)
        if frame >= 28:
            draw.line((8, 28, 14, 28), fill="#9b866a")
            draw.line((49, 28, 55, 28), fill="#9b866a")
    for i, (y, sway, release) in enumerate(((10, 5, 2), (25, -5, 4), (32, 3, 7))):
        age = frame - release
        if age >= 3:
            continue
        dx = max(0, age + 1) * (4 if i != 1 else -4)
        dy = max(0, age + 1) * 2
        left, right, lift = 3 + dx, 60 + dx, y + dy
        draw.line((left, lift + 6, right, lift + sway + 6), fill=(20, 18, 24, 150), width=3)
        wood(draw, [(left, lift), (right, lift + sway), (right, lift + sway + 6), (left, lift + 6)],
             (left + 1, lift, right - 1, lift + sway), shade="#6d543f")
        draw.line((left + 4, lift + 3, right - 5, lift + sway + 3), fill="#503d32")
        draw.point((left + 3, lift + 2), fill="#29262a")
        draw.point((right - 3, lift + sway + 4), fill="#29262a")
    if frame < 10:
        dust(draw, 29, 21, frame - 2, 91, 8)
        dust(draw, 38, 36, frame - 7, 112, 7)
    return img


def moonlight_frame(frame):
    img = pixels(MOONLIGHT_SIZE)
    opening = shade_opening(frame)
    if not opening:
        return img
    draw = ImageDraw.Draw(img)
    length = round(28 + 72 * opening)
    for y in range(length):
        if 43 <= y <= 49:
            continue  # Shadow from the horizontal sash.
        centre = 65 - y * .44
        half = (9 + y * .105) * (.72 + .28 * opening)
        gap = 1.6
        alpha = round((118 - y * .67) * (.44 + .56 * opening) * min(1., (length - y) / 10))
        colour = (93, 150, 216, alpha)
        for left, right in ((centre - half, centre - gap), (centre + gap, centre + half)):
            if left < right:
                draw.line((round(left), y, round(right), y), fill=colour)
    return img


def save_sheet(name, frames):
    frames = list(frames)
    w, h = frames[0].size
    sheet = pixels((w * len(frames), h))
    for i, frame in enumerate(frames):
        sheet.alpha_composite(frame, (i * w, 0))
    sheet.save(OUTPUT / f"{name}.png", optimize=True)


def properties(obj):
    return {entry["name"]: entry["value"] for entry in obj.get("properties", ())}


def install(room):
    layers = {layer["name"]: layer for layer in room["layers"]}
    objects = layers["props_depth"]["objects"]
    originals = {properties(o).get("catalog_id"): o for o in objects}
    bed = originals["bed"]
    curtain = originals["drawn_curtain"]
    atlas = Image.open(EXPLORATION / "mansion_props" / "sprites.png").convert("RGBA")

    def crop(obj):
        p = properties(obj)
        x, y, w, h = (p[f"source_{key}"] for key in ("x", "y", "width", "height"))
        return atlas.crop((x, y, x + w, y + h))

    bed_original = crop(bed)
    OUTPUT.mkdir(exist_ok=True)
    save_sheet("floor", (floor_frame(i) for i in range(14)))
    save_sheet("bed", (bed_frame(bed_original, i) for i in range(BED_LAST_FRAME + 1)))
    save_sheet("lantern", (lantern_frame(i) for i in range(14)))
    save_sheet("window", (window_frame(i) for i in range(WINDOW_LAST_FRAME + 1)))
    save_sheet("moonlight", (moonlight_frame(i) for i in range(WINDOW_LAST_FRAME + 1)))
    north_wall().save(OUTPUT / "north_wall.png", optimize=True)
    plaster = pixels((55, 30)); draw = ImageDraw.Draw(plaster)
    draw.polygon([(1, 7), (7, 6), (12, 3), (21, 5), (27, 2), (34, 5), (38, 9), (47, 10),
                  (42, 13), (34, 12), (29, 15), (19, 13), (14, 10), (8, 12)], fill="#4e4749")
    draw.line([(4, 7), (12, 4), (19, 6), (26, 3)], fill="#6d6562")
    draw.line([(14, 8), (22, 7), (29, 12), (33, 11)], fill="#38343a")
    wood(draw, [(12, 24), (36, 17), (41, 18), (39, 21), (13, 27)], (14, 24, 37, 18))
    wood(draw, [(18, 25), (40, 23), (43, 25), (42, 27), (18, 29)], (19, 25, 40, 24))
    draw.point((46, 24), fill="#786054")
    plaster.save(OUTPUT / "decay.png", optimize=True)

    # Keep the source atlas props for Tiled and for regenerating the repair art.
    for obj in (bed, curtain, originals["rumpled_blanket"]):
        obj["visible"] = False
    existing = {o["name"]: o for layer in layers.values() for o in layer.get("objects", ())}

    def add(layer, name, x, y, size, kind, **values):
        fields = {bool: "bool", int: "int", float: "float", str: "string"}
        obj = existing.get(name)
        if obj is None:
            obj = {"id": room["nextobjectid"], "name": name}
            layers[layer]["objects"].append(obj)
            room["nextobjectid"] += 1
        obj.update(x=x, y=y, width=size[0], height=size[1], type=kind, visible=True, rotation=0,
                   properties=[dict(name=k, value=v, type=fields[type(v)]) for k, v in values.items()])

    add("spawns", "hoshi_entrance", 518, 318, (0, 0), "")
    add("props_depth", "hoshi_floor_art", 530, 296, FLOOR_SIZE, "sprite", repair_prop="floor",
        sprite="hoshi_repairs/floor.png", depth_offset=-300)
    add("props_depth", "hoshi_bed_art", bed["x"] - 12, bed["y"] - 13, BED_SIZE, "sprite",
        repair_prop="bed", sprite="hoshi_repairs/bed.png", depth_offset=bed["height"] + 13 - BED_SIZE[1])
    add("props_depth", "hoshi_lantern_art", 723, 198, LANTERN_SIZE, "sprite", repair_prop="lantern",
        sprite="hoshi_repairs/lantern.png", depth_offset=14)
    add("props_depth", "hoshi_north_wall", 544, 128, NORTH_WALL_SIZE, "sprite",
        sprite="hoshi_repairs/north_wall.png", depth_offset=-400)
    add("props_depth", "hoshi_curtain_damage", 656, 128, WINDOW_SIZE, "sprite",
        repair_prop="window", sprite="hoshi_repairs/window.png", depth_offset=-120)
    add("props_depth", "hoshi_moonlight", 623, 176, MOONLIGHT_SIZE, "sprite", repair_prop="window",
        sprite="hoshi_repairs/moonlight.png", depth_offset=-380, light_overlay=True)
    add("props_depth", "hoshi_peeling_plaster", 611, 159, plaster.size, "sprite",
        sprite="hoshi_repairs/decay.png", depth_offset=-90)
    add("collision", "hoshi_floor_barrier", 540, 306, (44, 27), "", repair_prop="floor")
    add("entities", "hoshi_repair_floor", 540, 306, (44, 27), "repair", repair_prop="floor", interaction_distance=25)
    add("entities", "hoshi_repair_bed", 679, 220, (33, 37), "repair", repair_prop="bed", interaction_distance=23)
    add("entities", "hoshi_repair_lantern", 723, 212, (15, 26), "repair", repair_prop="lantern", interaction_distance=19)
    add("entities", "hoshi_repair_window", 666, 176, (44, 8), "repair", repair_prop="window", interaction_distance=23)
    add("lights", "hoshi_lantern_light", 735, 217, (0, 0), "light", repair_prop="lantern",
        color="#ffc480", radius=46.0, intensity=1.27, enabled=True)


if __name__ == "__main__":
    room = json.loads(ROOM.read_text())
    install(room)
    ROOM.write_text(json.dumps(room, ensure_ascii=False, indent=2) + "\n")
