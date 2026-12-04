#!/usr/bin/env python3
"""Build the separate courtyard mansion from its shell and room sources."""

import argparse
import io
import json
import math
import random
from itertools import groupby
from pathlib import Path

from PIL import Image, ImageDraw, ImageOps

import courtyard_stair_art as stair_art
from courtyard_door_art import LOCK_FRAMES, lock_sheet, paneled_doorway
from alpina_art import CABIN_COLUMNS, EXTERIOR_MODULES, INNER_ROW, OUTER_ROW, cabin_tileset
from electrical_room_art import STYLES as ELECTRICAL_STYLES, electrical_tileset
from greenhouse_concept_art import THEMES as GREENHOUSE_THEMES
import hoshi_corridor_art as gallery_art
import map_editing
from hoshi_room_catalog import HOSHI_ROOM, HOSHI_ROOM_PATH, hoshi_room_entries
from mari_room_catalog import MARI_ROOM, MARI_ROOM_PATH, mari_room_entries
from mounted_art import masonry_tile, mount_metadata
from operating_room_art import clinical_tileset
from kitchen_art import cabinet_floor_wear, cabinet_wall_wear, sliding_cabinet
from radio_art import library_radio_sounds, library_radio_sprites, ring_sprites

ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / "Assets/Mansion"
SOURCE = Path(__file__).with_name("sources") / "courtyard"
TILE = 16
PAD = 2
CEMETERY_TERRAIN = 1024
CEMETERY_TERRAIN_ROWS = ("moss", "earth", "gravel", "stone")
CLINICAL_TERRAIN = 1088
ELECTRICAL_TERRAIN = 1120
ELECTRICAL_OFFSETS = {name: index * 12 for index, name in enumerate(ELECTRICAL_STYLES)}
ALPINA_TERRAIN = 1184
MARI_ROOM_TERRAIN = 1248
HOSHI_ROOM_TERRAIN = 1312
FURNITURE_ATLAS = 4096
KITCHEN_TERRAIN = 1536
KITCHEN_HERBAL = KITCHEN_TERRAIN + 4 * 8
HOSHI_KITCHEN = "hoshi_kitchen"
GREENHOUSE_TERRAIN = 1664
GREENHOUSE_TILESET = "Props/Sprites/tiles/greenhouse_concepts/terrain.tsj"
GREENHOUSE_OFFSETS = {f"greenhouse_concept_{theme}": index * 16
                      for index, theme in enumerate(GREENHOUSE_THEMES)}
GALLERY_TERRAIN = 1792
FOUNTAIN_TILES = 4
FLOORS = {
    "hall": ("#454352", "#383947", "#555260", "#2c303c", "tile"),
    "archive": ("#493b37", "#40322f", "#594740", "#30282b", "plank"),
    "bedroom": ("#48404b", "#39343f", "#564953", "#302a34", "plank"),
    "parlor": ("#513e47", "#463640", "#604953", "#352a36", "plank"),
    "kitchen": ("#535650", "#434843", "#656862", "#343b3c", "tile"),
    "darkroom": ("#53303c", "#422b36", "#643b48", "#332330", "tile"),
    "greenhouse": ("#3d514b", "#354640", "#50635b", "#283a3a", "tile"),
    "yard": ("#263e3c", "#2d4643", "#3b5146", "#273635", "grass"),
    "yard_path": ("#4e585b", "#414e54", "#596264", "#303f46", "tile"),
    "attic": ("#544238", "#473831", "#625447", "#362e30", "plank"),
}
SIDES = {
    "n": (0, -1, "h", 0, 0), "s": (0, 1, "h", 0, 1),
    "w": (-1, 0, "v", 0, 0), "e": (1, 0, "v", 1, 0),
}


def read(path):
    return json.loads(path.read_text(encoding="utf-8"))


def encode(json_data):
    return (json.dumps(json_data, ensure_ascii=False, indent=2) + "\n").encode()


def properties(source):
    return {entry["name"]: entry["value"] for entry in source.get("properties", [])}


def tiled_properties(values):
    types = {str: "string", bool: "bool", int: "int", float: "float"}
    return [{"name": key, "type": types[type(value)], "value": value}
            for key, value in values.items()]


def px(value):
    return round(TILE * (value + PAD))


def cells(bounds):
    x, y, w, h = bounds
    for row in range(y, y + h):
        for column in range(x, x + w):
            yield column, row


def image(width, height):
    art = Image.new("RGBA", (width, height))
    return art, ImageDraw.Draw(art)


def floor_tile(style, variant):
    colors = FLOORS[style]
    base, shade, grain, seam, finish = colors
    art, draw = image(TILE, TILE)
    draw.rectangle((0, 0, 15, 15), fill=base)
    rng = random.Random(variant)
    if finish == "plank":
        for row in (0, 4, 8, 12):
            if (row + variant) % 3:
                draw.rectangle((0, row, 15, row+2), fill=shade)
            draw.line((0, row+3, 15, row+3), fill=seam)
            x = (row*3 + variant*5) % 16
            draw.line((x, row, x, row+2), fill=seam)
            draw.line((1, row, 6 if x>7 else 11, row), fill=grain)
    elif finish == "tile":
        draw.rectangle((0, 0, 15, 15), fill=seam)
        draw.rectangle((1, 1, 14, 14), fill=base if variant % 2 else shade)
        draw.line((1, 1, 14, 1), fill=grain)
        draw.line((1, 14, 14, 14), fill=shade)
    for _ in range(10 if finish == "grass" else 4):
        x, y = rng.randrange(2, 14), rng.randrange(2, 14)
        draw.point((x, y), fill=rng.choice((shade, grain)))
    return art


WALL_PAPERS = {
    "hall": ("#58565b", "#666367", "#999080", "#40414b"),
    "parlor": ("#574153", "#695265", "#947e86", "#3a2f3d"),
    "bedroom": ("#4d515b", "#5a5d6b", "#8d8686", "#363744"),
    "archive": ("#564c46", "#655952", "#a89075", "#3c3539"),
    "kitchen": ("#535f5d", "#647471", "#97978a", "#364448"),
    "greenhouse": ("#3a5350", "#4d665d", "#849083", "#2c4144"),
    "attic": ("#54474a", "#655456", "#897668", "#373036"),
}


def wall_top(rim=(), window=False, exterior=()):
    art, draw = image(TILE, TILE)
    draw.rectangle((0, 0, 15, 15), fill="#050609")
    outlines = {"n": (0, 0, 15, 0), "s": (0, 15, 15, 15),
                "w": (0, 0, 0, 15), "e": (15, 0, 15, 15)}
    for side in rim:
        if side in exterior:
            x1, y1, x2, y2 = outlines[side]
            dx, dy = -SIDES[side][0], -SIDES[side][1]
            draw.line((x1+dx, y1+dy, x2+dx, y2+dy), fill="#465466")
            draw.line((x1+2*dx, y1+2*dy, x2+2*dx, y2+2*dy), fill="#303b49")
            for joint in (3, 10):
                x, y = (joint, y1) if dx == 0 else (x1, joint)
                draw.line((x+dx, y+dy, x+2*dx, y+2*dy), fill="#232b36")
        draw.line(outlines[side], fill="#65717a")
    if window:
        draw.rectangle((2, 0, 13, 15), fill="#272f3a")
        draw.rectangle((4, 0, 11, 15), fill="#637f8b")
        draw.line((5, 0, 5, 15), fill="#99adb1")
        draw.line((2, 8, 13, 8), fill="#3c4b57", width=2)
    return art


def glazing_tile(course):
    art, draw = image(TILE, TILE)
    if course == "vertical":
        draw.rectangle((0, 0, 15, 15), fill="#293d46")
        draw.rectangle((2, 0, 13, 14), fill="#557982")
        draw.line((4, 0, 4, 14), fill="#92afb1")
        draw.line((11, 0, 8, 14), fill="#6c9094", width=2)
        draw.line((2, 0, 13, 0), fill="#a0b0ad")
    elif course == "top":
        draw.rectangle((0, 0, 15, 15), fill="#253842")
        draw.line((0, 3, 15, 3), fill="#738991")
        draw.line((0, 12, 15, 12), fill="#46646d")
        draw.line((0, 0, 0, 15), fill="#64818a")
    else:
        draw.rectangle((0, 0, 15, 15), fill="#3c5961" if course == 1 else "#537781")
        draw.line((5, 0, 2, 15), fill="#72939a", width=2)
        draw.line((13, 0, 9, 15), fill="#64858d")
        draw.line((0, 0, 0, 15), fill="#273d47", width=2)
        if course == 1:
            draw.rectangle((0, 12, 15, 15), fill="#314950")
            draw.line((0, 12, 15, 12), fill="#849d9b")
    return art


def cellar_staircase(width, length):
    art, draw = image(width, length)
    draw.rectangle((0, 0, width-1, length-1), fill="#18171f")
    for y in range(4, length-3, 7):
        light = y * 40 // length
        base = (48+light, 43+light, 48+light)
        draw.rectangle((3, y, width-4, min(y+3,length-2)), fill=base)
        draw.line((3, y, width-4, y), fill=tuple(c+18 for c in base))
    for x in (0, width-2):
        draw.rectangle((x, 0, x+1, length-1), fill="#64626b")
    draw.rectangle((0, 0, width-1, 2), fill="#151720")
    draw.line((2, length-1, width-3, length-1), fill="#827466")
    return art.transpose(Image.Transpose.ROTATE_90)


def wall_face(style, variant, course, window=False):
    if style == "darkroom":
        art = masonry_tile(style, variant, course)
        if window:
            paint_wall_window(ImageDraw.Draw(art))
        return art
    paper, pattern, plaster, dado = WALL_PAPERS[style]
    art, draw = image(TILE, 2*TILE)
    draw.rectangle((0, 0, 15, 31), fill=paper)
    if style in ("kitchen", "greenhouse"):
        for y in range(1, 25, 6):
            draw.line((0, y, 15, y), fill=dado)
            x = 4 if y % 4 == 1 else 12
            draw.line((x, y, x, min(y+5, 25)), fill=dado)
            draw.line((0, y+1, 15, y+1), fill=pattern)
    else:
        for x in (2, 10):
            draw.line((x, 0, x, 25), fill=pattern)
            for y in (5, 15, 23):
                draw.line((x-1, y+1, x+2, y-2), fill=pattern)
                draw.point((x+1, y+2), fill=pattern)
    if variant in (2, 3):
        tear = [(0, 0), (8, 0), (7, 5), (11, 8), (9, 12), (13, 16), (8, 19), (9, 23), (3, 25), (0, 23)]
        if variant == 3:
            tear = [(15-x, min(y+3, 25)) for x, y in tear]
        draw.polygon(tear, fill=plaster, outline=dado)
        crack = [(4, 5), (3, 9), (6, 12), (3, 16), (4, 20)]
        draw.line([(15-x if variant == 3 else x, y) for x, y in crack], fill=dado)
        rng = random.Random(19 + variant)
        for _ in range(22):
            x, y = rng.randrange(16), rng.randrange(24)
            if art.getpixel((x, y))[:3] == tuple(bytes.fromhex(plaster[1:])):
                draw.point((x, y), fill=pattern)
    elif variant == 1:
        draw.polygon(((0, 16), (3, 20), (8, 19), (13, 23), (15, 24), (15, 28), (0, 28)), fill=dado)
    draw.rectangle((0, 26, 15, 31), fill=dado)
    draw.line((0, 26, 15, 26), fill=pattern)
    draw.line((0, 30, 15, 30), fill="#28303a")
    if window:
        paint_wall_window(draw)
    return art.crop((0, course*TILE, TILE, (course+1)*TILE))


def paint_wall_window(draw):
    draw.rectangle((0, 1, 15, 14), fill="#303941")
    draw.rectangle((2, 3, 13, 11), fill="#637f8b")
    draw.line((2, 3, 13, 3), fill="#9ab4b8")
    draw.line((7, 3, 7, 12), fill="#3b4b55", width=2)
    draw.line((0, 14, 15, 14), fill="#7a7f77")


def exterior_wall_tiles():
    path = ASSETS / "Locations/Courtyard/mansion_night_walls.tsj"
    tileset = read(path)
    tiles = {}
    with Image.open(path.with_name(tileset["image"])) as source:
        for tile in tileset["tiles"]:
            meta = properties(tile)
            row, col = divmod(tile["id"], tileset["columns"])
            x, y = col*TILE, row*TILE
            course = 0 if meta["part"] == "top" else 1
            key = meta["material"], meta["module"], course
            tiles[key] = source.crop((x, y, x+TILE, y+TILE)).convert("RGBA")
    return tiles


def exterior_wall_face(tile, window):
    if not window:
        return tile
    art = tile.copy()
    paint_wall_window(ImageDraw.Draw(art))
    return art


def bar_gate_art(opened):
    art, draw = image(2*TILE, TILE+18)
    wood, edge, shadow, brass = "#76513e", "#9e6d50", "#2e2228", "#be955b"
    # Both leaves use the same floor line in their open and closed positions.
    if opened:
        draw.polygon(((0, 3), (4, 1), (6, 12), (6, 27), (0, 31)), fill=wood, outline=shadow)
        draw.polygon(((31, 3), (27, 1), (25, 12), (25, 27), (31, 31)), fill=wood, outline=shadow)
        draw.line((2, 5, 4, 13, 4, 25), fill=edge)
        draw.line((29, 5, 27, 13, 27, 25), fill=edge)
        draw.point((4, 18), fill=brass)
        draw.point((27, 18), fill=brass)
    else:
        for x in (0, TILE):
            draw.rectangle((x, 4, x+15, 29), fill=wood, outline=shadow)
            draw.line((x+1, 5, x+14, 5), fill=edge, width=2)
            draw.rectangle((x+2, 10, x+13, 23), fill="#583936", outline=shadow)
            for plank in (5, 9):
                draw.line((x+plank, 11, x+plank, 22), fill=edge)
            draw.line((x+1, 26, x+14, 26), fill=edge)
        for x in (1, 29):
            for y in (8, 24):
                draw.rectangle((x, y, x+1, y+1), fill=brass)
        draw.line((13, 17, 18, 17), fill=brass, width=2)
    return art


FRONT_DOOR_COLORS = {
    "paneled": ("#60453e", "#b48767", "#77544a", "#986f56", "#3b2b30"),
    "glazed": ("#3d5652", "#99a893", "#4b675f", "#72938b", "#253b3e"),
    "reinforced": ("#464854", "#999886", "#66574e", "#8a7562", "#30303a"),
    "electronic": ("#444b57", "#858f99", "#4e535a", "#646c75", "#252932"),
}
FRONT_DOOR_STYLES = {
    "door": "paneled",
    "glass": "glazed",
    "furniture": "reinforced",
    "beam": "reinforced",
}


def front_door_style(door):
    if "art" in door:
        art = door["art"]
        return FRONT_DOOR_STYLES.get(art, art)
    return door.get("style", "paneled")


def open_door_stem(axis, style):
    return f"open_{style}_h" if axis == "h" and style != "paneled" else f"open_{axis}"


def entrance_threshold_art(powered):
    art, draw = image(40, 6)
    draw.rounded_rectangle((0, 0, 39, 5), radius=1, fill="#414447", outline="#25292d")
    draw.line((2, 0, 37, 0), fill="#786e5e")
    draw.rectangle((3, 1, 36, 4), fill="#1b2425")
    lens, shine = ("#80ffc0", "#ccffe0") if powered else ("#35453d", "#4b5c53")
    for left in (5, 16, 27):
        draw.rectangle((left, 2, left+7, 3), fill=lens)
        draw.line((left+1, 2, left+6, 2), fill=shine)
    return art


def front_doorway(style, opened=False, barricade=None):
    frame, light, leaf, detail, shade = FRONT_DOOR_COLORS[style]
    art, draw = image(2*TILE, 2*TILE)
    draw.rectangle((0, 0, 31, 3), fill=shade)
    draw.line((0, 1, 31, 1), fill=frame)
    draw.line((2, 2, 29, 2), fill=light)
    if opened:
        draw.rectangle((3, 4, 28, 5), fill=shade)
        draw.line((4, 6, 27, 6), fill=frame)
        draw.line((1, 30, 30, 30), fill=shade)
        draw.line((3, 31, 28, 31), fill=frame)
        draw.line((3, 7, 3, 29), fill=leaf)
        draw.line((4, 9, 4, 28), fill=shade)
        draw.point((3, 19), fill=light)
    else:
        draw.rectangle((3, 4, 28, 31), fill=leaf, outline=shade)
        if style == "paneled":
            for top, bottom in ((6, 16), (20, 28)):
                draw.rectangle((6, top, 25, bottom), fill=shade)
                draw.rectangle((7, top+1, 24, bottom-1), fill=detail)
                draw.line((9, bottom-2, 23, bottom-2), fill=leaf)
        elif style == "glazed":
            draw.rectangle((5, 5, 26, 22), fill=shade)
            for y in (6, 14):
                for x in (6, 17):
                    draw.rectangle((x, y, x+8, y+6), fill=detail)
                    draw.line((x+1, y+4, x+4, y+1), fill=light)
            draw.rectangle((6, 25, 25, 28), fill=shade)
            draw.line((7, 26, 24, 26), fill=detail)
        else:
            for x in (8, 14, 20, 26):
                draw.line((x, 5, x, 29), fill=shade)
                draw.line((x-1, 6, x-1, 29), fill=detail)
            for y in (7, 24):
                draw.rectangle((4, y, 27, y+3), fill=frame)
                draw.line((4, y, 27, y), fill=light)
                for x in (6, 15, 25):
                    draw.point((x, y+2), fill=shade)
        draw.rectangle((23, 17, 26, 20), fill=shade)
        draw.line((24, 18, 26, 18), fill="#c6a579")
        draw.point((24, 19), fill="#8a6c58")
        if barricade in ("furniture", "beam"):
            draw.polygon(((2, 25), (25, 12), (29, 18), (6, 30)), fill="#614940", outline="#362935")
            draw.line((5, 25, 26, 14), fill="#a17c61")
            draw.line((7, 28, 27, 17), fill="#7e6050")
        elif barricade == "glass":
            draw.line((7, 24, 24, 26), fill="#363840", width=5)
            draw.line((24, 26, 28, 8), fill="#363840", width=5)
            draw.line((6, 22, 23, 24, 26, 8), fill="#a69c82")

    for x, inner in ((0, 2), (31, 29)):
        draw.rectangle((min(x, inner), 3, max(x, inner), 31), fill=frame)
        draw.line((x, 3, x, 31), fill=shade)
        draw.line((inner, 3, inner, 27), fill=light)
    if style == "glazed":
        draw.line((5, 1, 26, 1), fill=detail)
        for x in (11, 20):
            draw.point((x, 1), fill=shade)
    elif style == "reinforced":
        for x in (5, 26):
            draw.point((x, 1), fill=light)
        for x in (1, 30):
            for y in (8, 24):
                draw.point((x, y), fill=light)
    elif style == "electronic":
        draw.rectangle((0, 12, 4, 20), fill="#202630", outline="#12161d")
        draw.line((1, 13, 3, 13), fill="#656d79")
        draw.line((2, 15, 2, 16), fill="#66ff92" if opened else "#ff665b")
        draw.line((1, 18, 3, 18), fill="#4a525f")
    return art


def side_doorway(style, opened=False):
    w, h = TILE, 2*TILE
    art, draw = image(w, h)
    if opened:
        for y in (0, h-1):
            draw.line((0, y, w-1, y), fill="#635c5b")
        return art
    tones = {
        "door": ("#504755", "#78676a", "#34303b"),
        "furniture": ("#6b5448", "#9d7c58", "#3d3437"),
        "glass": ("#526371", "#8fa1a6", "#303941"),
        "beam": ("#574653", "#906f67", "#362935"),
    }
    wood, trim, shade = tones[style]
    draw.rectangle((0, 0, w-1, h-1), fill=shade)
    draw.rectangle((2, 2, w-3, h-3), fill=wood)
    for x in range(4, w-3, 5):
        draw.line((x, 3, x, h-4), fill=trim)
    if style == "door":
        draw.rectangle((w-6, h//2, w-4, h//2+2), fill="#b99463")
    else:
        draw.line((2, h-7, w-3, 8), fill=trim, width=3)
        draw.line((2, h//2-4, w-3, h-4), fill=shade, width=2)
        draw.point((3, h-8), fill="#b6a08b")
    return art


def planter(roses):
    art, draw = image(49, 29)
    draw.rectangle((1, 14, 47, 27), fill="#554448", outline="#323036")
    draw.line((3, 26, 45, 26), fill="#916f59")
    draw.rectangle((3, 13, 45, 20), fill="#383735", outline="#7b6860")
    rng = random.Random(int(roses))
    for x in (8, 14, 21, 28, 35, 40):
        y = rng.randrange(6, 15)
        draw.line((x, 19, x, y), fill="#688e67")
        draw.line((x, y+4, x+3, y+2), fill="#436d52")
        draw.line((x, y+5, x-3, y+2), fill="#7fa585")
        if roses:
            draw.ellipse((x-2, y-2, x+2, y+2), fill="#9d475f", outline="#5b3045")
            draw.point((x, y-1), fill="#d96d83")
        else:
            draw.polygon(((x-3, y+3), (x, y-1), (x+3, y+2), (x, y+5)), fill="#8da975")
    return art


def library_art():
    statue, draw = image(24, 43)
    outline, shadow, stone, highlight = "#272633", "#535061", "#837c8b", "#b8b2ba"
    draw.polygon([(2, 36), (5, 33), (18, 33), (21, 36), (21, 41), (2, 41)],
                 fill=shadow, outline=outline)
    draw.line((4, 36, 18, 36), fill=highlight)
    draw.rectangle((4, 39, 18, 40), fill=stone)
    draw.polygon([(7, 33), (8, 24), (6, 20), (5, 16), (8, 13), (10, 12),
                  (10, 10), (8, 8), (8, 4), (10, 1), (14, 1), (16, 4),
                  (16, 8), (14, 11), (15, 13), (18, 15), (18, 20), (16, 24),
                  (17, 33)], fill=stone, outline=outline)
    draw.polygon([(12, 12), (16, 14), (18, 17), (15, 25), (16, 32),
                  (13, 32), (11, 24), (14, 18)], fill=shadow)
    draw.line([(10, 3), (9, 6), (11, 9)], fill=highlight)
    draw.line([(9, 14), (7, 17), (10, 21), (10, 26), (9, 31)], fill=highlight)
    draw.line([(11, 14), (11, 17), (13, 19), (11, 22)], fill=outline)
    draw.line((7, 33, 17, 33), fill=highlight)

    pictures = {"Props/Sprites/objects/library_statue/front.png": statue}
    folder = "Props/Sprites/hanging_objects/library_painting"
    for name, sky, distance, ground, water in (
        ("valley", "#b18373", "#634859", "#4b5c53", "#a38d76"),
        ("lake", "#8994a0", "#4b596a", "#374752", "#667c83"),
        ("hills", "#9d737d", "#624958", "#564351", "#ac8971"),
    ):
        painting, draw = image(24, 23)
        draw.rectangle((0, 0, 23, 22), fill="#38272d")
        draw.rectangle((1, 1, 22, 21), fill="#99724e", outline="#c09864")
        draw.rectangle((3, 3, 20, 19), fill=sky, outline="#4c3633")
        draw.rectangle((15, 5, 17, 7), fill="#dfb894")
        draw.polygon([(4, 14), (8, 8), (13, 13), (17, 9), (19, 12), (19, 18), (4, 18)],
                     fill=distance)
        draw.polygon([(4, 15), (9, 13), (15, 16), (19, 14), (19, 18), (4, 18)],
                     fill=ground)
        draw.line([(12, 15), (10, 16), (13, 17), (12, 18)], fill=water)
        pictures[f"{folder}/{name}.png"] = painting

    side, draw = image(8, 22)
    draw.polygon([(0, 1), (7, 0), (7, 21), (0, 19)], fill="#805e4a", outline="#38272d")
    draw.line([(1, 2), (6, 1), (6, 19)], fill="#c09864")
    draw.polygon([(2, 4), (5, 3), (5, 17), (2, 16)], fill="#8994a0")
    draw.polygon([(2, 12), (4, 8), (5, 11), (5, 17), (2, 16)], fill="#4b596a")
    pictures[f"{folder}/side.png"] = side
    return pictures


def power_cable_art(ports):
    art, draw = image(TILE, TILE)
    center = (8, 8)
    for dx, dy in ports:
        edge = (8 + 8*dx, 8 + 8*dy)
        draw.line((center, edge), fill="#1e303a", width=5)
        draw.line((center, edge), fill="#45515a", width=3)
        draw.line((center, edge), fill="#687980")
    if len(ports) == 1:
        draw.rounded_rectangle((3, 3, 13, 13), radius=2, fill="#293d4a", outline="#687980")
        draw.rectangle((6, 6, 10, 10), fill="#45515a")
    else:
        draw.point(center, fill="#687980")
    return art


def outdoor_chest_art():
    chest, draw = image(32, 29)
    outline, metal, glint = "#292831", "#4d5858", "#8b9490"
    draw.ellipse((1, 21, 30, 28), fill="#263533")
    draw.rectangle((3, 10, 28, 25), fill="#604234", outline=outline)
    draw.polygon([(2, 13), (3, 7), (7, 3), (24, 3), (28, 7), (29, 13)],
                 fill="#805d43", outline=outline)
    draw.line([(4, 8), (8, 5), (23, 5), (27, 8)], fill="#ab8560")
    draw.line((5, 10, 26, 10), fill="#6b4b38")
    draw.line((4, 18, 27, 18), fill="#482f2b")
    draw.line((4, 23, 27, 23), fill="#765443")
    for x in (6, 23):
        draw.rectangle((x, 6, x+2, 24), fill=metal, outline=outline)
        draw.point([(x+1, 8), (x+1, 15), (x+1, 22)], fill=glint)
    draw.line((3, 13, 28, 13), fill=outline)
    draw.rectangle((13, 12, 18, 19), fill="#9d8053", outline=outline)
    draw.line((14, 13, 17, 13), fill="#c6a777")
    draw.line((15, 16, 15, 18), fill=outline)
    return chest


def courtyard_art():
    fountain, d = image(FOUNTAIN_TILES * TILE, FOUNTAIN_TILES * TILE)
    d.ellipse((2, 5, 61, 63), fill="#293d42", outline="#364f58", width=2)
    d.ellipse((2, 1, 61, 60), fill="#698087", outline="#293d42", width=2)
    d.ellipse((6, 5, 57, 56), fill="#4e666c", outline="#a0a9a0")
    d.ellipse((10, 9, 53, 52), fill="#344e53", outline="#6c8c8a")
    for angle in range(0, 360, 45):
        d.arc((3, 2, 60, 59), angle + 3, angle + 38, fill="#819690")
    d.arc((15, 14, 48, 47), 19, 155, fill="#7d9c9b")
    d.arc((19, 18, 44, 43), 195, 335, fill="#6c8c8a")
    d.ellipse((26, 24, 37, 35), fill="#364f58", outline="#698087")
    d.ellipse((23, 18, 40, 35), fill="#819690", outline="#aab3a4")
    d.ellipse((26, 21, 37, 32), fill="#4e666c", outline="#6c8c8a")
    d.line((31, 16, 31, 26), fill="#a2c2c1", width=2)
    d.arc((18, 16, 31, 37), 202, 289, fill="#8fb5b8")
    d.arc((32, 16, 45, 37), 253, 337, fill="#8fb5b8")
    for x, y in ((17, 30), (32, 41), (44, 32), (30, 13)):
        d.point((x, y), fill="#a2c2c1")
    vase, d = image(13, 20)
    d.line((6, 14, 5, 4), fill="#587c62")
    d.ellipse((2, 1, 8, 6), fill="#aa5a6e", outline="#62384f")
    d.polygon(((3, 11), (9, 11), (11, 17), (8, 19), (4, 19), (2, 17)), fill="#546b7a")
    can, d = image(19, 16)
    d.ellipse((5, 5, 15, 15), fill="#617783", outline="#354b57")
    d.arc((11, 3, 18, 12), 245, 110, fill="#9baea9", width=2)
    d.line((8, 11, 1, 6), fill="#708992", width=2)
    toilet, d = image(23, 38)
    d.rectangle((3, 0, 19, 14), fill="#939692", outline="#343c43")
    d.line((4, 2, 18, 2), fill="#b0b2a1")
    d.ellipse((3, 13, 19, 34), fill="#a9aca5", outline="#35454a", width=2)
    d.ellipse((7, 17, 15, 28), fill="#575f68", outline="#787d76")
    d.rectangle((8, 32, 14, 37), fill="#727e7d", outline="#35454a")
    bathtub, d = image(46, 26)
    d.rounded_rectangle((1, 5, 44, 24), 6, fill="#616c72", outline="#343c43")
    d.rounded_rectangle((1, 1, 44, 20), 6, fill="#a9aca5", outline="#35454a")
    d.rounded_rectangle((4, 4, 41, 16), 5, fill="#727e7d", outline="#787d76")
    d.line((10, 4, 35, 4), fill="#b0b2a1")
    d.rectangle((6, 2, 8, 8), fill="#617783")
    d.point((7, 2), fill="#b0b2a1")
    d.point((12, 10), fill="#343c43")
    altar, d = image(32, 27)
    d.polygon(((2, 20), (7, 15), (24, 15), (30, 20), (27, 25), (5, 25)),
              fill="#373039", outline="#231e28")
    d.rectangle((7, 9, 24, 21), fill="#54454a", outline="#373039")
    d.polygon(((4, 6), (9, 2), (23, 2), (27, 6), (27, 11), (4, 11)),
              fill="#746064", outline="#373039")
    d.line((6, 7, 25, 7), fill="#a18781")
    d.polygon(((15, 3), (18, 5), (15, 8), (12, 5)), fill="#914c59")
    gate_path = ASSETS / "Locations/Street/props/iron_gate_closed.png"
    with Image.open(gate_path) as source:
        gate = source.convert("RGBA")
    gate.putalpha(gate.getchannel("A").point(lambda alpha: 255 if alpha >= 128 else 0))
    w, h = gate.size
    gate_open = Image.new("RGBA", (w, h))
    for left, right, edge in ((0, w//2, 0), (w//2, w, w-10)):
        leaf = gate.crop((left, 0, right, h)).resize((10, h), Image.Resampling.NEAREST)
        gate_open.alpha_composite(leaf, (edge, 0))
    with Image.open(ASSETS / "Props/Sprites/objects/cemetery_iron_fence/side.png") as source:
        side_gate = source.convert("RGBA")
    side_gate_open = Image.new("RGBA", side_gate.size)
    for top, bottom in ((0, 10), (side_gate.height-8, side_gate.height)):
        side_gate_open.alpha_composite(side_gate.crop((0, top, TILE, bottom)), (0, top))
    veranda_steps, d = image(3*TILE, 3*TILE)
    d.rectangle((0, 0, 47, 47), fill="#343a41")
    for row in range(3):
        y = row*TILE
        d.rectangle((1, y+1, 46, y+11), fill=("#6a6e71", "#787b79", "#878882")[row])
        d.line((2, y+1, 45, y+1), fill="#a2a19a")
        d.line((2, y+12, 45, y+12), fill="#3b4145")
    return {
        "fountain": fountain, "rose_vase": vase,
        "roses": planter(True), "herbs": planter(False), "watering_can": can,
        "toilet": toilet, "bathtub": bathtub,
        "stair_cellar": cellar_staircase(2*TILE, 4*TILE),
        "stair_medical_down": cellar_staircase(5*TILE, 7*TILE),
        "altar": altar, "iron_gate_closed": gate, "iron_gate_open": gate_open,
        "iron_gate_side_closed": side_gate, "iron_gate_side_open": side_gate_open, "veranda_steps": veranda_steps,
        "west_entry_steps": veranda_steps.transpose(Image.Transpose.ROTATE_90).resize(
            (4*TILE, 4*TILE), Image.Resampling.NEAREST),
    }


def altar_stone():
    art, d = image(TILE, TILE)
    d.polygon(((2, 5), (5, 2), (12, 3), (14, 7), (13, 12), (9, 14), (3, 12)),
              fill="#57414c", outline="#382e3b")
    d.line((4, 6, 7, 4, 11, 5), fill="#936a70")
    d.point((8, 8), fill="#c37877")
    return art


class TileAtlas:
    def __init__(self):
        self.images = {}

    def tile(self, key, maker):
        if key not in self.images:
            self.images[key] = (len(self.images) + 1, maker())
        return self.images[key][0]

    def finish(self):
        columns = 8
        image_width = columns * TILE
        image_height = ((len(self.images) + columns - 1) // columns) * TILE
        atlas = Image.new("RGBA", (image_width, image_height))
        for gid, art in self.images.values():
            index = gid - 1
            atlas.paste(art, (index % columns * TILE, index // columns * TILE))
        tileset = {
            "type": "tileset", "name": "Courtyard terrain", "tilewidth": TILE,
            "tileheight": TILE, "columns": columns, "tilecount": len(self.images),
            "image": "terrain.png", "imagewidth": image_width, "imageheight": image_height,
        }
        return atlas, tileset


def edge_cells(axis, x, y, length=2):
    if axis not in ("h", "v"):
        raise ValueError(f"Unknown wall orientation {axis}")
    return [(axis, x + (i if axis == "h" else 0), y + (i if axis == "v" else 0))
            for i in range(length)]


def edge_neighbors(edge):
    axis, x, y = edge
    return ((x, y-1) if axis == "h" else (x-1, y)), (x, y)


def power_cable_cells(bends):
    route = []
    for (x, y), (next_x, next_y) in zip(bends, bends[1:]):
        dx, dy = next_x-x, next_y-y
        if bool(dx) == bool(dy):
            raise ValueError(f"Power cable segments must run along a grid axis: {(x, y)} -> {(next_x, next_y)}")
        length = abs(dx) + abs(dy)
        route.extend((x + dx*i//length, y + dy*i//length) for i in range(length))
    route.append(tuple(bends[-1]))
    return route


def tile_rectangles(positions):
    # Merge identical horizontal runs between adjacent rows.
    runs = {}
    for y, row in groupby(sorted((y, x) for x, y in positions), key=lambda point: point[0]):
        for _, run in groupby(enumerate(x for _, x in row), key=lambda entry: entry[1]-entry[0]):
            columns = [x for _, x in run]
            runs.setdefault((columns[0], columns[-1]), []).append(y)
    for (x, last_x), rows in runs.items():
        for _, run in groupby(enumerate(rows), key=lambda entry: entry[1]-entry[0]):
            ys = [y for _, y in run]
            yield x, ys[0], last_x-x+1, ys[-1]-ys[0]+1


class CourtyardMap:
    def __init__(self, plan, suite, atlas, old_map):
        self.plan, self.suite, self.atlas = plan, suite, atlas
        self.owner = {}
        self.windows = set()
        self.glazed = set()
        self.open_edges = set()
        self.openings = set()
        self.door_headers = set()
        self.wall_cells = {}
        self.wall_types = {}
        self.detail_ids = set()
        self.unlit_combat_sectors = []
        tile_layers = ("floor", "carpets", "walls", "props_back", "props_front", "overhead")
        layers = ("floor", "carpets", "walls", "props_back", "props_depth", "props_front",
                  "overhead", "collision", "entities", "triggers", "spawns", "lights")
        if "ghost_spawns" in plan or any(
                field in suite.rooms[room]
                for room in plan["rooms"] for field in ("combat", "vignette", "restoration")):
            layers += ("atmosphere",)
        if any(suite.rooms[room].get("wall_calls") for room in plan["rooms"]):
            layers += ("ring_vfx",)
        for room, parts in plan["rooms"].items():
            for bounds in parts:
                for position in cells(bounds):
                    if position in self.owner:
                        raise ValueError(f"{room} overlaps {self.owner[position]} at {position}")
                    self.owner[position] = room
        yard = plan.get("yard", {})
        self.paving = {cell for part in yard.get("paving", []) for cell in cells(part)}
        self.cemetery_terrain = {
            point: row
            for row, material in enumerate(CEMETERY_TERRAIN_ROWS)
            for bounds in yard.get("cemetery_terrain", {}).get(material, [])
            for point in cells(bounds)
        }
        if yard:
            for bounds in yard["bounds"]:
                for position in cells(bounds):
                    self.owner.setdefault(position, "#yard")
            for position in self.paving:
                self.owner.setdefault(position, "#yard")
        extent = (max(x for x, _ in self.owner) + 1, max(y for _, y in self.owner) + 1)
        width, height = plan.get("size", extent)
        if width < extent[0] or height < extent[1]:
            raise ValueError(f"{plan['title']} exceeds its map size")
        self.width, self.height = width + PAD*2, height + PAD*2
        self.layers = {}
        self.next_object = 1
        for index, name in enumerate(layers, 1):
            layer = {"id": index, "name": name, "visible": name not in ("collision", "spawns")}
            if name in tile_layers:
                layer.update(type="tilelayer", width=self.width, height=self.height,
                             data=[0] * (self.width*self.height))
            else:
                layer.update(type="objectgroup", objects=[])
            self.layers[name] = layer
        self.player = {key: value for key, value in properties(old_map).items()
                       if key.startswith("player_")}

    def tile(self, layer, x, y, gid):
        self.layers[layer]["data"][(y+PAD)*self.width + x+PAD] = gid

    def add(self, layer, name, x, y, w=0, h=0, kind="", **props):
        obj = {"id": self.next_object, "name": name, "type": kind, "visible": True,
               "x": x, "y": y, "width": w, "height": h}
        if props:
            obj["properties"] = tiled_properties(props)
        self.layers[layer]["objects"].append(obj)
        self.next_object += 1
        return obj

    def tag_detail(self, obj, namespace, source, kind, explicit=None):
        identifier = f"{namespace}/{explicit}" if explicit else map_editing.stable_id(namespace, source)
        if identifier in self.detail_ids:
            raise ValueError(f"Duplicate editor ID {identifier}")
        self.detail_ids.add(identifier)
        map_editing.tag(obj, identifier, kind)
        return identifier

    def placed_detail(self, item, room, origin_x, origin_y):
        x, y = item.get("cell", item.get("at"))
        collisions = self.layers["collision"]["objects"]
        before = len(collisions)
        if "furniture" in item or "floor_object" in item:
            self.floor_prop(item, room, origin_x + x, origin_y + y)
        elif "wall_object" in item or "hanging_object" in item:
            self.mounted_prop(item, room, origin_x, origin_y)
        else:
            self.sprite(item, (origin_x + x, origin_y + y))
        obj = self.layers["props_depth"]["objects"][-1]
        if flag := self.suite.rooms.get(room, {}).get("vacated_after"):
            for detail in [obj, *collisions[before:]]:
                detail.setdefault("properties", []).extend(tiled_properties({"vacated_after": flag}))
        if any(key in item for key in ("hanging_object", "power_panel", "repair", "condition")):
            return
        kind = "wall" if "wall_object" in item else "floor"
        signature = {key: item[key] for key in ("cell", "at", "wall_object", "furniture",
                                               "floor_object", "asset", "atlas") if key in item}
        identifier = self.tag_detail(obj, f"{room}/{kind}", signature, kind, item.get("editor_id"))
        for collision in collisions[before:]:
            map_editing.tag(collision, identifier, "companion")

    def doors(self):
        for field, glazing in (("windows", self.windows), ("glazed", self.glazed)):
            for axis, x, y, length in self.plan.get(field, []):
                for edge in edge_cells(axis, x, y, length):
                    owners = [self.owner.get(point) for point in edge_neighbors(edge)]
                    if sum(room not in (None, "#yard") for room in owners) != 1:
                        raise ValueError(f"Window {edge} does not face the outside")
                    glazing.add(edge)
        for door in self.plan.get("doors", []):
            axis, x, y = door["at"]
            length = door.get("length", 2)
            passage = door.get("open_passage", False)
            valid_width = length in (2, 3, 4) if axis == "h" else length == 2
            if type(length) is not int or length < 1 or (not passage and not valid_width):
                raise ValueError(f"Unsupported door length: {door['id']}")
            level = door.get("lock_level", 0)
            if type(level) is not int or level not in (0, 1, 2) or (
                    level and (axis != "h" or passage or door.get("story_condition") or "art" in door)):
                raise ValueError(f"Invalid lock level or doorway: {door['id']}")
            for edge in edge_cells(axis, x, y, length):
                owners = {self.owner.get(point) for point in edge_neighbors(edge)}
                if owners != set(door["rooms"]) or edge in self.open_edges or edge in self.windows or edge in self.glazed:
                    raise ValueError(f"Door {door['id']} has no matching partition at {edge}: {owners}")
                self.open_edges.add(edge)
                self.openings.update(self.wall_footprint(edge))
                if axis == "h":
                    self.door_headers.add((edge[1], y-1))
            self.emit_door(door)

    def emit_door(self, door):
        axis, x, y = door["at"]
        length = door.get("length", 2)
        level = door.get("lock_level", 0)
        left = px(x) - (TILE if axis == "v" else 0)
        story = door.get("story_condition")
        if story:
            w, h = (length*TILE, 2*TILE) if axis == "h" else (TILE, length*TILE)
            style = front_door_style(door) if axis == "h" else None
            art = {} if door.get("open_passage") else {
                "sprite_closed": self.suite.sized_picture(f"{style}_h", (w, h)),
                "sprite_open": self.suite.sized_picture(open_door_stem(axis, style), (w, h)),
            }
            if style == "electronic" and art:
                art["electronic_indicator"] = True
            self.add("entities", door["id"], left, px(y), w, h, "door",
                     story_condition=story, hidden_fixture=not art, prompt=door.get("prompt", "Inspect the passage"),
                     interaction_distance=door.get("interaction_distance", 18), **art)
            return
        if door.get("open_passage"):
            return
        top = px(y)
        w, h = (length*TILE if axis == "h" else TILE), 2*TILE
        style = front_door_style(door) if axis == "h" else None
        open_sprite = self.suite.sized_picture(open_door_stem(axis, style), (w, h))
        if "art" not in door and not level:
            if axis == "h":
                self.add("entities", door["id"], left, top, w, h, "door",
                         sprite_closed=self.suite.sized_picture(f"{style}_h", (w, h)), sprite_open=open_sprite,
                         starts_open=door.get("starts_open", False), interaction_distance=18)
            else:
                self.add("props_depth", door["id"], left, top, w, h, "sprite",
                         sprite=open_sprite, depth_offset=-100)
            return
        stem = f'{door.get("art", style)}_{axis}'
        gate_id = door.get("gate", door["id"])
        extras = {}
        if level:
            extras.update(lock_level=level, lock_sprite=f"Locations/Courtyard/lock_{level}_{length}.png",
                          lock_frames=LOCK_FRAMES)
        if "unlock_after" in door:
            extras["courtyard_unlock_after"] = door["unlock_after"]
        if "clear_from" in door:
            extras["courtyard_clear_from"] = door["clear_from"]
        self.add("entities", door["id"], left, top, w, h, "door", courtyard_gate=gate_id,
                 sprite_closed=self.suite.sized_picture(stem, (w, h)), sprite_open=open_sprite,
                 prompt=door.get("prompt", "Inspect the door"), message=door.get("message", "The passage is open."),
                 interaction_distance=18, **extras)

    @staticmethod
    def wall_footprint(edge):
        axis, x, y = edge
        return [(x, y-1), (x, y), (x, y+1)] if axis == "h" else [(x-1, y)]

    def floors(self):
        for x, y in sorted(set(self.owner) | self.openings):
            owner = self.owner.get((x, y))
            cemetery_row = self.cemetery_terrain.get((x, y))
            if owner == "#yard" and cemetery_row is not None:
                variant = (x*23 + y*11) % 3
                self.tile("floor", x, y, CEMETERY_TERRAIN + cemetery_row*3 + variant)
                continue
            if owner == "#yard":
                style = "yard_path" if (x, y) in self.paving else "yard"
            elif owner:
                style = self.suite.rooms[owner]["floor"]
            else:
                style = "yard_path"
            self.tile("floor", x, y, self.floor_gid(style, x, y))

    def floor_gid(self, style, x, y):
        variant = (x*23 + y*11) % 4
        if style == HOSHI_KITCHEN:
            # The row in the kitchen atlas contains two clean tiles, a stain and a crack.
            wear = (x*43 + y*29 + x*y*7) % 41
            offset = 2 if wear < 3 else 3 if wear > 38 else int(wear % 5 == 0)
            return KITCHEN_HERBAL + offset
        if style == "clinical":
            return CLINICAL_TERRAIN + variant
        if style == "cabin":
            return ALPINA_TERRAIN + variant
        if style in ELECTRICAL_OFFSETS:
            return ELECTRICAL_TERRAIN + ELECTRICAL_OFFSETS[style] + variant
        if style in GREENHOUSE_OFFSETS:
            return GREENHOUSE_TERRAIN + GREENHOUSE_OFFSETS[style] + variant
        if style == MARI_ROOM:
            finish = random.Random(x*317 + y*101).choices(("plain", "worn", "stained"), (19, 3, 1))[0]
            plank = f"{finish}_{'ab'[x % 2]}"
            return self.suite.mari_tiles["floor", plank, "front"]
        return self.atlas.tile((style, variant), lambda: floor_tile(style, variant))

    def walls(self):
        edges = {"h": set(), "v": set()}
        caps = {}
        faces = {}
        exterior_rims = {}
        fence_cells = {(x, y) for segment in self.plan.get("yard", {}).get("fences", [])
                       for _, x, y in edge_cells(*segment)}
        front = next((door["at"] for door in self.plan.get("doors", []) if door["id"] == "front"), None)
        for (x, y), owner in self.owner.items():
            if owner == "#yard":
                continue
            for dx, dy, axis, ox, oy in SIDES.values():
                if self.owner.get((x+dx, y+dy)) != owner:
                    edges[axis].add((axis, x+ox, y+oy))
        for edge in sorted(edges["h"]):
            _, x, y = edge
            north, south = (self.owner.get(point) for point in edge_neighbors(edge))
            room = north if south in (None, "#yard") else south
            style = self.suite.rooms[room].get("wall", self.suite.rooms[room]["floor"])
            variant = random.Random(x*317 + y*101).choices(range(4), weights=(18, 4, 4, 3))[0]
            facade = None
            if south == "#yard":
                if room == "hall" and front and y == front[2]:
                    facade = "carved"
                elif room == "alpina":
                    facade = "cabin"
                elif room == "archive":
                    facade = "brick"
                else:
                    facade = "plaster"
                previous, following = ("h", x-1, y), ("h", x+1, y)
                if previous in self.open_edges or previous not in edges["h"]:
                    module = "left_end"
                elif following in self.open_edges or following not in edges["h"]:
                    module = "right_end"
                else:
                    module = ("plain", "weathered", "cracked", "worn")[variant]
            columns = [x]
            if ("h", x-1, y) not in edges["h"] and ({("v", x, y-1), ("v", x, y)} & edges["v"]):
                columns.append(x-1)
            for column in columns:
                glazed = column == x and edge in self.glazed
                caps[column, y-1] = "glass_top" if glazed else "solid"
                if north == "#yard":
                    exterior_rims.setdefault((column, y-1), set()).add("n")
                elif south == "#yard":
                    exterior_rims.setdefault((column, y-1), set()).add("s")
                for course in range(2):
                    if column != x and (column, y+course) in fence_cells:
                        continue
                    window = (column == x and edge in self.windows and course == 0)
                    faces[column, y+course] = None if glazed or window else (column, y+2)
                    if glazed:
                        self.wall_cells[column, y+course] = self.atlas.tile(
                            ("glazing", course), lambda: glazing_tile(course))
                        continue
                    if style == "cabin":
                        if facade == "cabin":
                            row, col = OUTER_ROW, EXTERIOR_MODULES.index(module)
                        else:
                            row, col = INNER_ROW, variant
                        self.wall_cells[column, y+course] = ALPINA_TERRAIN + (row+course)*CABIN_COLUMNS + col
                        continue
                    if facade:
                        tile = self.suite.exterior_tiles[facade, module, course]
                        key = ("exterior_wall", facade, module, course, window)
                        self.wall_cells[column, y+course] = self.atlas.tile(
                            key, lambda: exterior_wall_face(tile, window))
                        continue
                    if style == "clinical" or style in ELECTRICAL_OFFSETS:
                        if style == "clinical":
                            base, atlas, first_row = CLINICAL_TERRAIN, self.suite.clinical_atlas, 0
                        else:
                            offset = ELECTRICAL_OFFSETS[style]
                            base, atlas = ELECTRICAL_TERRAIN + offset, self.suite.electrical_atlas
                            first_row = offset // 4
                        gid = base + 4 + course*4 + variant
                        if window:
                            offset_x, offset_y = variant*TILE, (first_row+course+1)*TILE
                            art = atlas.crop((offset_x, offset_y, offset_x+TILE, offset_y+TILE))
                            paint_wall_window(ImageDraw.Draw(art))
                            gid = self.atlas.tile((style, "window", variant, course), lambda: art)
                        self.wall_cells[column, y+course] = gid
                        continue
                    if style in GREENHOUSE_OFFSETS:
                        index = GREENHOUSE_OFFSETS[style] + 4 + course*4 + variant
                        gid = GREENHOUSE_TERRAIN + index
                        if window:
                            art = self.suite.greenhouse_tile(index)
                            paint_wall_window(ImageDraw.Draw(art))
                            gid = self.atlas.tile((style, "window", variant, course), lambda: art)
                        self.wall_cells[column, y+course] = gid
                        continue
                    if style == MARI_ROOM:
                        material = ("wallpaper", "panelling")[course]
                        finish = ("plain", "worn", "damp", "split")[variant]
                        self.wall_cells[column, y+course] = self.suite.mari_tiles[material, finish, "front"]
                        continue
                    if style == HOSHI_KITCHEN and not window:
                        self.wall_cells[column, y+course] = KITCHEN_HERBAL + 4 + course
                        continue
                    face_style = "kitchen" if style == HOSHI_KITCHEN else style
                    material_variant = column % 3 if face_style == "darkroom" else variant
                    key = ("wall_face", face_style, material_variant, course, window)
                    self.wall_cells[column, y+course] = self.atlas.tile(
                        key, lambda: wall_face(face_style, material_variant, course, window))
        # As in the plan, the vertical strip occupies the entire junction column.
        for edge in sorted(edges["v"]):
            _, x, y = edge
            caps[x-1, y] = "glass_vertical" if edge in self.glazed else "window" if edge in self.windows else "solid"
            west, east = (self.owner.get(point) for point in edge_neighbors(edge))
            if west == "#yard":
                exterior_rims.setdefault((x-1, y), set()).add("w")
            elif east == "#yard":
                exterior_rims.setdefault((x-1, y), set()).add("e")
        for position in self.openings:
            self.wall_cells.pop(position, None)
            if position not in self.door_headers:
                caps.pop(position, None)
        for (x, y), kind in sorted(caps.items()):
            if kind.startswith("glass_"):
                course = kind.removeprefix("glass_")
                self.wall_cells[x, y] = self.atlas.tile(("glazing", course), lambda: glazing_tile(course))
            else:
                rim = tuple(side for side, (dx, dy, *_) in SIDES.items() if (x+dx, y+dy) not in caps)
                exterior = tuple(side for side in rim if side in exterior_rims.get((x, y), ()))
                gid = self.atlas.tile(("wall_top", rim, kind, exterior),
                                      lambda: wall_top(rim, kind == "window", exterior))
                # The cap remains visible above the doorway while its floor stays walkable.
                if (x, y) in self.door_headers:
                    self.tile("overhead", x, y, gid)
                else:
                    self.wall_cells[x, y] = gid
        for (x, y), gid in sorted(self.wall_cells.items()):
            self.tile("walls", x, y, gid)
            point = (x, y)
            if point in caps:
                self.wall_types[point] = "wall_top"
            else:
                front = faces[point]
                can_mount = (front in self.owner or front in self.openings) and front not in self.wall_cells
                self.wall_types[point] = "wall_mountable" if can_mount else "wall_unmountable"
        for point in self.door_headers & caps.keys():
            self.wall_types[point] = "wall_top"

    def collisions(self):
        occupied = set(self.owner) | self.openings
        self.add_wall_collisions(occupied)

    def add_wall_collisions(self, occupied):
        blocked = set(self.wall_cells)
        blocked.update((x, y) for x in range(-PAD, self.width-PAD)
                       for y in range(-PAD, self.height-PAD) if (x, y) not in occupied)
        for stair in self.plan.get("stairs", []):
            blocked.difference_update(cells(stair["at"]))
        for x, y, w, h in tile_rectangles(blocked):
            self.add("collision", "Стена или граница карты", px(x), px(y), w*TILE, h*TILE, "wall")

    def apply_plan_tiles(self, floor, routes, room):
        width, height = floor["width"], floor["height"]
        if (width, height) != (self.width - 2*PAD, self.height - 2*PAD):
            raise ValueError(f"{floor['mapId']}: the layout and the approved plan have different bounds")
        shades = {(i % width, i // width): color for i, color in enumerate(floor["pixels"])}
        materials = {color: style for style, (color, _) in map_editing.MATERIALS.items()}
        terrain = {color: style for style, color in map_editing.FLOOR_COLORS.items()}
        walls = {color: role for role, (color, _) in map_editing.WALL_TYPES.items()}
        locks = {color: kind for kind, color in map_editing.DOOR_COLORS.items()}
        circuits = {cable["panel"]: power_cable_cells(cable["bends"]) for cable in routes.get("power_cables", ())}
        branches = [power_cable_cells(bends) for bends in routes.get("power_cable_branches", ())]
        cable_routes = [*circuits.values(), *branches]
        cable_points = {point for route in cable_routes for point in route}
        if len(cable_points) != sum(len(route) for route in cable_routes):
            raise ValueError(f"{floor['mapId']}: the cable routes overlap")
        cable_color = "#46d4cf"
        # A cable can be drawn over the tile that belongs to a door or its lintel.
        if {point for point, color in shades.items() if color == cable_color} != {
                point for point in cable_points if shades.get(point) not in walls}:
            raise ValueError(f"{floor['mapId']}: the cable routes do not match the edited plan")
        door_points = {point for point, color in shades.items() if color in locks}
        doors = []
        original_doors = {door["id"]: door for door in self.plan["doors"]}
        for route in routes["doors"]:
            name, (x, y) = route["id"], route["at"]
            color = shades[x, y]
            length = route.get("length", 0)
            if not length:
                while shades.get((x + length, y)) == color:
                    length += 1
            footprint = set(cells((x, y, length, 2)))
            uncovered = footprint - cable_points
            valid_lengths = (2, 3, 4, 5) if locks.get(color) == "story" else (2, 3, 4)
            if (color not in locks or length not in valid_lengths or not uncovered <= door_points or
                    any(shades[p] != color for p in uncovered) or
                    any(shades[p] != cable_color for p in footprint & cable_points)):
                raise ValueError(f"Door {name} has no matching rectangle in the edited plan")
            door_points -= footprint
            inherited = original_doors.get(name, {})
            door = {key: inherited[key] for key in ("style", "art", "gate", "prompt", "message", "interaction_distance")
                    if key in inherited}
            door.update(id=name, at=["h", x, y], length=length, lock_level=locks[color], plan_type=locks[color])
            if route.get("condition"):
                door["story_condition"] = route["condition"]
            if route.get("unlock_after"):
                door["unlock_after"] = route["unlock_after"]
                door["lock_level"] = route.get("lock_level", inherited.get("lock_level"))
                if door["lock_level"] not in (1, 2):
                    raise ValueError(f"Door {name} needs a lock level for its restoration unlock")
            if route.get("open_passage"):
                door["open_passage"] = True
            if locks[color] == "story" and not (door.get("story_condition") or door.get("unlock_after")):
                raise ValueError(f"Story door {name} has no condition")
            doors.append(door)
        if door_points:
            raise ValueError(f"Unnamed door cells in {floor['mapId']}: {sorted(door_points)}")

        # Door lintels keep their artwork above the open passage.
        headers = {(x + i, y-1) for door in doors for _, x, y in (door["at"],) for i in range(door["length"])}
        headers.update(map(tuple, routes.get("lintels", ())))
        openings = set(map(tuple, routes.get("openings", ())))
        previous_walls = self.wall_types
        previous_cells = self.wall_cells
        previous_owner = self.owner
        room_geometry = routes.get("room_geometry", {})
        content_rooms = {name: parts for name, parts in room_geometry.items() if parts}
        if room_geometry:
            self.owner = {point: name for point, name in previous_owner.items() if name not in room_geometry}
            for name, parts in content_rooms.items():
                for bounds in parts:
                    self.owner.update(dict.fromkeys(cells(bounds), name))
            self.plan["rooms"] = {name: parts for name, parts in self.plan["rooms"].items()
                                  if name not in room_geometry}
            self.plan["rooms"].update(content_rooms)
        ground = self.layers["floor"]["data"]
        self.wall_types, self.wall_cells = {}, {}
        occupied = set()
        for (x, y), color in shades.items():
            idx = (y + PAD)*self.width + x + PAD
            role = walls.get(color)
            if role:
                self.wall_types[x, y] = role
                original = previous_cells.get((x, y))
                if original and (previous_walls[x, y] == "wall_top") == (role == "wall_top"):
                    gid = self.layers["walls"]["data"][idx]
                elif role == "wall_top":
                    rim = tuple(side for side, (dx, dy, *_) in SIDES.items()
                                if shades.get((x+dx, y+dy)) != color)
                    gid = self.atlas.tile(("wall_top", rim, "solid", ()), lambda: wall_top(rim))
                else:
                    style = next((materials[shades[x, y + step]] for step in (1, 2, 3)
                                  if shades.get((x, y + step)) in materials), "hall")
                    course = int(shades.get((x, y - 1)) in walls and
                                 walls[shades[x, y - 1]] != "wall_top")
                    variant = (x*23 + y*11) % 4
                    if style == "clinical":
                        gid = CLINICAL_TERRAIN + 4 + course*4 + variant
                    else:
                        style = style if style in WALL_PAPERS else {"mari_room": "parlor",
                                                                   "greenhouse_concept_water": "greenhouse"}.get(style, "hall")
                        gid = self.atlas.tile(("wall_face", style, variant, course, False),
                                              lambda: wall_face(style, variant, course))
                if (x, y) in headers or (x, y) in openings:
                    self.tile("overhead", x, y, gid if (x, y) in headers else 0)
                    self.tile("walls", x, y, 0)
                    if not ground[idx]:
                        self.tile("floor", x, y, self.floor_gid("hall", x, y))
                    occupied.add((x, y))
                else:
                    self.tile("walls", x, y, gid)
                    self.wall_cells[x, y] = gid
                    self.tile("carpets", x, y, 0)
                continue
            self.tile("walls", x, y, 0)
            self.tile("overhead", x, y, 0)
            if color == "#000000":
                for layer in ("floor", "carpets", "props_back", "props_front"):
                    self.tile(layer, x, y, 0)
                continue
            occupied.add((x, y))
            style = materials.get(color)
            if style:
                owner = self.suite.rooms.get(previous_owner.get((x, y)), {})
                if not ground[idx] or owner.get("floor") != style:
                    self.tile("floor", x, y, self.floor_gid(style, x, y))
            elif color in terrain:
                style = terrain[color]
                cemetery = self.cemetery_terrain.get((x, y))
                if style == "cemetery" or (style == "yard_path" and cemetery is not None):
                    row = 3 if style == "yard_path" else cemetery if cemetery is not None else 0
                    gid = CEMETERY_TERRAIN + row*3 + (x*23 + y*11) % 3
                else:
                    gid = self.floor_gid(style, x, y)
                self.tile("floor", x, y, gid)
            elif not ground[idx] or self.owner.get((x, y)) != previous_owner.get((x, y)):
                owner = self.suite.rooms.get(self.owner.get((x, y)), {})
                self.tile("floor", x, y, self.floor_gid(owner.get("floor", "hall"), x, y))

        self.layers["collision"]["objects"][:] = [obj for obj in self.layers["collision"]["objects"]
                                                   if obj["type"] != "wall"]
        self.add_wall_collisions(occupied)
        self.layers["entities"]["objects"][:] = [
            obj for obj in self.layers["entities"]["objects"]
            if obj["type"] != "door" or obj["name"] not in original_doors
        ]
        self.layers["props_depth"]["objects"][:] = [
            obj for obj in self.layers["props_depth"]["objects"] if obj["name"] not in original_doors
        ]
        for door in doors:
            self.emit_door(door)
        self.room_content(content_rooms, clip_rugs=True)
        for panel, route in circuits.items():
            self.power_cable(route, panel)
        for route in branches:
            self.power_cable(route)
        if cabinet := routes.get("cabinet"):
            door = next(door for door in doors if door["id"] == cabinet["door"])
            self.kitchen_cabinet(cabinet, door)
        if circuits:
            front = next(door for door in doors if door["id"] == "front")
            for panel, route in circuits.items():
                self.entrance_indicator(front, panel, route[-1])
            self.entrance_threshold(front)
        self.apply_plan_placements(routes.get("placements", []))
        if room_geometry:
            self.room_atmosphere()
        room["nextobjectid"] = self.next_object
        next(prop for prop in room["properties"] if prop["name"] == map_editing.WALL_MOUNTS_PROPERTY)["value"] = "".join(
            "1" if self.wall_types.get((x-PAD, y-PAD)) == "wall_mountable" and (x-PAD, y-PAD) in self.wall_cells else "0"
            for y in range(self.height) for x in range(self.width)
        )
        return doors

    def apply_plan_placements(self, placements):
        collisions = self.layers["collision"]["objects"]
        for placement in placements:
            layer = placement.get("layer", "props_depth")
            identifier = placement.get("detail")
            name = placement.get("name")
            objects = [obj for obj in self.layers[layer]["objects"]
                       if (properties(obj).get("vz_detail_id") == identifier if identifier else obj["name"] == name)]
            if len(objects) != 1:
                raise ValueError(f"{identifier or name}: expected one matching placement in {layer}")
            dx, dy = (round(value*TILE) for value in placement["by"])
            for obj in objects:
                attrs = properties(obj)
                linked = []
                if layer == "props_depth":
                    if identifier:
                        linked = [other for other in collisions if properties(other).get("vz_detail_id") == identifier]
                    elif "footprint_x" in attrs:
                        x, y = attrs["footprint_x"], attrs["footprint_y"]
                        linked = [other for other in collisions
                                  if (other["x"], other["y"], other["name"]) == (x, y, obj["name"])]
                for other in [obj, *linked]:
                    map_editing.shifted(other, dx, dy)
                    for prop in other.get("properties", []):
                        if prop["name"] == "vz_detail_base_x":
                            prop["value"] += dx
                        elif prop["name"] in ("vz_detail_base_y", "shadow_origin_y"):
                            prop["value"] += dy

    def sprite(self, item, anchor):
        x, y = anchor
        extras = {}
        if "atlas" in item:
            template = self.suite.fixtures[item["atlas"]]
            asset = properties(template)
            w, h = template["width"], template["height"]
            extras = {key: value for key, value in asset.items()
                      if key.startswith("source_") or key == "tileset_firstgid"}
            label, kind = template["name"], "atlas_sprite"
        else:
            path = item["asset"]
            full_w, h = self.suite.size(path)
            frames = item.get("frames", 1)
            if full_w % frames:
                raise ValueError(f"{path} has no integral {frames}-frame grid")
            w = full_w // frames
            extras["sprite"] = path
            if "overlay_sprite" in item:
                overlay = item["overlay_sprite"]
                if self.suite.size(overlay) != (w, h):
                    raise ValueError(f"{overlay} does not match the frame size of {path}")
                extras["overlay_sprite"] = overlay
            asset_path = Path(path)
            label, kind = asset_path.stem, "sprite"
            if asset_path.parts[:3] == ("Props", "Sprites", "objects"):
                label = f"{asset_path.parent.name}_{label}"
        if "repair" in item:
            extras["repair_prop"] = item["repair"]
        if "depth" in item:
            extras["depth_offset"] = item["depth"]
        if "condition" in item:
            extras["story_condition"] = item["condition"]
        label = item.get("name", label)
        self.add("props_depth", label, px(x)-w//2, px(y)-h, w, h, kind, **extras)
        if "feet" in item:
            cw, ch = (round(value*TILE) for value in item["feet"])
            self.add("collision", label, px(x)-cw//2, px(y)-ch, cw, ch)

    def restoration_variant(self, item, room, entry, view, frames):
        if "unlit_variant" not in item and "lit_section" not in item:
            return {}
        variant = item.get("unlit_variant")
        unlit = entry["views"].get(variant)
        section = item.get("lit_section")
        if (not unlit or unlit["size"] != view["size"] or unlit["footprint"] != view["footprint"]
                or unlit.get("frames", entry.get("frames", 1)) != 1 or frames != 1
                or not any(zone["id"] == section for zone in self.suite.rooms[room].get("restoration", []))):
            raise ValueError(f"{entry['name']} in {room} needs a matching unlit variant and restoration section")
        return dict(unlit_variant=variant, sprite_unlit=unlit["sprite"], lit_section=section)

    def floor_prop(self, item, room, x, y):
        category = "floor_object" if "floor_object" in item else "furniture"
        decor = category == "floor_object"
        key = item[category]
        if type(x) is not int or type(y) is not int:
            raise ValueError(f"{key} needs a whole floor cell in {room}")
        facing = item.get("facing", "front")
        catalog = self.suite.floor_objects if decor else self.suite.furniture
        entry = catalog[key]
        view = entry["views"][facing]
        columns, rows = view["footprint"]
        if any(self.owner.get(point) != room or point in self.wall_cells
               for point in cells((x, y, columns, rows))):
            raise ValueError(f"{key} does not fit on the floor of {room} at {(x, y)}")
        w, h = view["size"]
        footprint_w, footprint_h = columns * TILE, rows * TILE
        if w != footprint_w or h < footprint_h or (decor and h != footprint_h):
            raise ValueError(f"{key} {facing} artwork does not match its floor dimensions")
        left, top = px(x), px(y)
        name = entry["name"]
        asset_id = {f"{category}_id": key}
        extra = {"repair_prop": item["repair"]} if "repair" in item else {}
        extra.update(self.restoration_variant(item, room, entry, view, entry.get("frames", 1)))
        if "repair_section" in item:
            extra["repair_section"] = item["repair_section"]
        if "before_restoration" in item:
            section = item["before_restoration"]
            if not decor or entry.get("solid") or not any(
                    zone["id"] == section for zone in self.suite.rooms[room].get("restoration", [])):
                raise ValueError(f"{key} in {room} needs a restoration section and no collision")
            extra["before_restoration"] = section
        if decor:
            extra["depth_offset"] = -footprint_h - 1
        self.add("props_depth", name, left, top + footprint_h - h, w, h, "sprite",
                 sprite=view["sprite"], **asset_id, facing=facing,
                 footprint_width=columns, footprint_depth=rows,
                 footprint_x=left, footprint_y=top, **extra)
        if entry.get("solid", not decor):
            self.add("collision", name, left, top, footprint_w, footprint_h)

    def mounted_prop(self, item, room, origin_x, origin_y):
        category = "wall_object" if "wall_object" in item else "hanging_object"
        key, variant = item[category], item["variant"]
        entry = self.suite.mounted[category][key]
        view = entry["views"][variant]
        width, height = view["size"]
        x, y = item["cell"]
        x, y = x + origin_x, y + origin_y
        columns, rows = view["footprint"]
        if category == "wall_object":
            # A mount can extend below an edge-on wall, but needs a wall behind it.
            if not any((col, row) in self.wall_cells
                       for col in range(math.floor(x), math.ceil(x + columns))
                       for row in range(math.floor(y), math.ceil(y + rows))):
                raise ValueError(f"{key} in {room} needs a wall at {item['cell']}")
        elif self.owner.get((math.floor(x + columns / 2), math.floor(y + rows / 2))) != room:
            raise ValueError(f"{key} in {room} needs a ceiling above the room")
        x, y = px(x), px(y)
        animation = {"power_panel": item["power_panel"], "sprite_frames": view["frames"]} if "power_panel" in item else {}
        animation.update(self.restoration_variant(item, room, entry, view, view.get("frames", 1)))
        self.add("props_depth", entry["name"], x, y, width, height, "sprite",
                 sprite=view["sprite"], **mount_metadata(category, key, variant, width, height, x, y), **animation)

    def service_gate(self, room, x, y):
        if any(self.owner.get(point) != room or point in self.wall_cells
               for point in cells((x, y, 2, 1))):
            raise ValueError(f"Bar service gate does not fit on the floor of {room} at {(x, y)}")
        closed = "Architecture/bar_gate/closed.png"
        opened = "Architecture/bar_gate/open.png"
        w, h = self.suite.size(closed)
        if w != 2*TILE or h < TILE or self.suite.size(opened) != (w, h):
            raise ValueError("Invalid dimensions for the bar service gate")
        self.add("entities", "bar_service_gate", px(x), px(y), w, TILE, "door",
                 sprite_closed=closed, sprite_open=opened, sprite_rise=h-TILE,
                 starts_open=False, service_gate=True, interaction_distance=18)

    def wall_painting(self, item, room, origin_x, origin_y):
        x, y = item["cell"]
        x, y = x + origin_x, y + origin_y
        columns = item["width"]
        width, height = columns*TILE, 2*TILE
        left, top = px(x), px(y)
        mounted = any((col, row) in self.wall_cells
                      for col in range(math.floor(x), math.ceil(x + columns))
                      for row in range(math.floor(y), math.ceil(y + 2)))
        if columns not in (2, 3) or not mounted:
            raise ValueError(f"{item['id']} needs a 2×2 or 3×2 wall mount in {room}")

        frame = Image.new("RGBA", (width, height))
        draw = ImageDraw.Draw(frame)
        with Image.open(ASSETS / item["artwork"]) as picture:
            picture = picture.convert("RGB")
            if item.get("fullscreen"):
                inset = ImageOps.contain(picture, (width - 2, height - 2), Image.Resampling.BOX)
                inset = inset.quantize(colors=32, dither=Image.Dither.NONE).convert("RGB")
                inset_x, inset_y = (width - inset.width)//2, (height - inset.height)//2
                right, bottom = inset_x + inset.width, inset_y + inset.height
                draw.rectangle((inset_x-1, inset_y-1, right, bottom), fill="#68453a")
                draw.line((inset_x-1, inset_y-1, right, inset_y-1), fill="#d0a570")
                draw.line((inset_x-1, inset_y, inset_x-1, bottom-1), fill="#a07450")
                frame.paste(inset, (inset_x, inset_y))
            else:
                inset = ImageOps.fit(picture, (width - 8, height - 8), Image.Resampling.LANCZOS)
                draw.rounded_rectangle((1, 1, width - 2, height - 2), radius=2, fill="#2b2229")
                draw.rectangle((2, 2, width - 3, height - 3), fill="#68453a")
                draw.line((3, 2, width - 4, 2), fill="#bd9364")
                draw.line((2, 3, 2, height - 4), fill="#a07450")
                draw.rectangle((3, 3, width - 4, height - 4), outline="#d0a570")
                frame.paste(inset, (4, 4))

        sprite = f"Props/Library-Art/{item['id']}_frame.png"
        self.suite.generated_sprites[sprite] = frame
        prop = self.add("props_depth", item["title"], left, top, width, height, "sprite",
                        mount="wall", depth_offset=-height, sprite=sprite)
        view_x, view_y = item["at"]
        target = self.interaction({"name": "View painting", **item}, origin_x + view_x, origin_y + view_y)
        identifier = self.tag_detail(prop, f"{room}/wall", item["cell"], "wall", item["id"])
        map_editing.tag(target, identifier, "companion")

    def wall_call(self, item, room, x, y):
        identifier = item["id"]
        size = 2*TILE
        if any(self.owner.get(cell) != room or cell not in self.wall_cells
               for cell in cells((x, y, 2, 2))):
            raise ValueError(f"{identifier} needs a 2x2 wall inside {room}")
        emitter_x, emitter_y, color = item["emitter"]
        if not (0 <= emitter_x < size and 0 <= emitter_y < size):
            raise ValueError(f"{identifier} has an emitter outside its sprite")
        left, top = px(x), px(y)

        def place(spec, condition=None):
            if self.suite.size(spec["sprite"]) != (size, size):
                raise ValueError(f"{identifier} needs a 2x2 sprite")
            visibility = {"story_condition": condition} if condition else {}
            self.add("props_depth", spec["name"], left, top, size, size, "sprite",
                     sprite=spec["sprite"], mount="wall", depth_offset=-size, **visibility)

        empty = item.get("empty")
        place(item, "radio_in_dock" if empty else None)
        if empty:
            place(empty, "carrying_radio")

        effect = item["ring_vfx"]
        full_width, frame_size = self.suite.size(effect)
        if full_width != 5*frame_size or frame_size < size or (frame_size - size) % 2:
            raise ValueError(f"{identifier} needs a centered, five-frame ring effect")
        margin = (frame_size - size)//2
        self.add("ring_vfx", identifier, left-margin, top-margin, frame_size, frame_size, "ring_vfx",
                 sprite=effect, ring_condition=item["ring_condition"])

        # Cast shadows from the room-facing side of the wall while centering the falloff on the LED.
        floor_y = y + 2
        col = x + emitter_x//TILE
        while (col, floor_y) in self.wall_cells:
            floor_y += 1
        if self.owner.get((col, floor_y)) != room:
            raise ValueError(f"{identifier} needs open floor on the room side")
        self.add("lights", identifier, left+emitter_x, top+emitter_y, kind="light",
                 color=color, radius=3*TILE, radius_y=3*TILE, intensity=1.55, shadow_origin_y=px(floor_y)+3)

    def room_content(self, rooms, clip_rugs=False):
        for room, parts in rooms.items():
            spec = self.suite.rooms[room]
            origin_x, origin_y = parts[0][:2]
            vacated_after = spec.get("vacated_after")
            room_state = {"vacated_after": vacated_after} if vacated_after else {}
            if vacated_after:
                for x, y, w, h in parts:
                    self.add("atmosphere", room, px(x), px(y), w*TILE, h*TILE, "vacated_room", **room_state)

            def at(x, y):
                return origin_x+x, origin_y+y

            for position in spec.get("greenhouse_floor_details", []):
                point = at(*position)
                if self.owner.get(point) != room or point in self.wall_cells:
                    raise ValueError(f"{room} floor detail does not fit at {position}")
                self.tile("floor", *point, GREENHOUSE_TERRAIN + GREENHOUSE_OFFSETS[spec["floor"]] + 15)
            for dx, dy, tile_id in spec.get("hoshi_tiles", []):
                position = at(dx, dy)
                surface = self.suite.hoshi_tiles[tile_id]
                if self.owner.get(position) != room or (position in self.wall_cells) != (surface == "wall"):
                    raise ValueError(f"{HOSHI_ROOM} tile {tile_id} does not fit in {room} at {(dx, dy)}")
                layer = "walls" if surface == "wall" else "floor"
                self.tile(layer, *position, HOSHI_ROOM_TERRAIN + tile_id)
            for dx, dy, width, height, style in spec.get("gallery_surfaces", []):
                wall = style in gallery_art.WALLS
                first = GALLERY_TERRAIN + self.suite.gallery_bands[style]
                if width < 1 or height < 1 or (wall and height != 2):
                    raise ValueError(f"Invalid gallery surface {style} in {room}")
                for col, row in cells((0, 0, width, height)):
                    position = at(dx + col, dy + row)
                    if self.owner.get(position) != room or (position in self.wall_cells) != wall:
                        raise ValueError(f"Gallery surface {style} does not fit in {room} at {position}")
                    index = row * 4 + col % 4 if wall else (col + row * 3) % 4
                    self.tile("walls" if wall else "floor", *position, first + index)
            for item in spec.get("props", []):
                self.placed_detail(item, room, origin_x, origin_y)
            for item in spec.get("wall_paintings", []):
                self.wall_painting(item, room, origin_x, origin_y)
            for item in spec.get("wall_calls", []):
                self.wall_call(item, room, *at(*item["cell"]))
            if "service_gate" in spec:
                self.service_gate(room, *at(*spec["service_gate"]))
            for rx, ry, w, h in spec.get("rugs", []):
                for y in range(h):
                    for x in range(w):
                        if clip_rugs and (origin_x + rx + x, origin_y + ry + y) in self.wall_cells:
                            continue
                        row = 2072 if y == 0 else 2088 if y == h-1 else 2080
                        gid = row if x == 0 else row+2 if x == w-1 else row+1
                        if row == 2080 and 0 < x < w-1:
                            gid = 2075+(x+y)%3
                        self.tile("carpets", *at(rx+x, ry+y), gid)
            lights = () if spec.get("unlit", False) else spec.get("lights", ())
            for index, (x, y, color, radius, intensity, *repair) in enumerate(lights):
                extras = {"repair_prop": repair[0]} if repair else {}
                gx, gy = at(x, y)
                light = self.add("lights", f"{room}_light_{index}", px(gx), px(gy), kind="light",
                                 color=color, radius=radius, intensity=intensity, **extras, **room_state)
                self.tag_detail(light, f"{room}/light", [x, y], "light")
            for actor in spec.get("actors", []):
                self.actor(actor, at(*actor["at"]))
            for ghost in spec.get("fleeing_characters", []):
                self.fleeing_character(ghost, at(*ghost["at"]))
            if "combat" in spec:
                self.combat(spec["combat"], origin_x, origin_y, unlit=spec.get("unlit", False))
            for item in spec.get("inspect", []):
                x, y = at(*item["at"])
                self.interaction(item, x, y)
            for section in spec.get("restoration", []):
                x, y, w, h = section["at"]
                requirements = {"requires": section["requires"]} if "requires" in section else {}
                self.add("atmosphere", section["id"], px(origin_x+x), px(origin_y+y),
                         w*TILE, h*TILE, "restoration", story_room=room, memory_cost=section["cost"], **requirements)
                x, y = at(*section["station"])
                self.interaction({"fixture": "lamp", **section, "action": "restore", "memory_cost": section["cost"]},
                                 x, y, **room_state)
                lx, ly, color, radius, intensity = section["light"]
                light = self.add("lights", section["id"], px(origin_x+lx), px(origin_y+ly), kind="light",
                                 color=color, radius=radius, intensity=intensity, lit_section=section["id"], **room_state)
                self.tag_detail(light, f"{room}/light", section["id"], "light", section["id"])

    def vignette(self, name, bounds, level):
        x, y, w, h = bounds
        self.add("atmosphere", name, px(x), px(y), w*TILE, h*TILE, "vignette", level=level)

    def fleeing_character(self, ghost, anchor, template=False):
        x, y = anchor
        w, h = ghost["frame_size"]
        extra = {"palette_map": ghost["palette_map"]} if "palette_map" in ghost else {}
        if "flee_speed_tiles" in ghost:
            extra["flee_speed_tiles"] = ghost["flee_speed_tiles"]
        name = ghost["id"]
        if template:
            name = f"spawn_template_{name}"
            extra["ghost_spawn_template"] = True
        actor = self.add("entities", name, px(x)-w//2, px(y)-h, w, h, "character",
                         display_name=ghost["name"], sprite=ghost["sprite"], frame_width=w,
                         frame_height=h, frames=ghost["frames"], fps=ghost["fps"],
                         flee_range_tiles=ghost["flee_range_tiles"], flee_fps=ghost["flee_fps"],
                         solid=False, **extra)
        actor["visible"] = not template

    def ghost_spawns(self):
        templates = [ghost for _, spec in sorted(self.suite.rooms.items())
                     for ghost in spec.get("fleeing_characters", [])]
        if not templates:
            return
        enabled = False
        for room, spec in self.plan.get("ghost_spawns", {}).items():
            maximum, chance = spec["max_count"], spec["chance"]
            if (room not in self.plan["rooms"] or type(maximum) is not int or maximum < 0
                    or type(chance) is not int or not 0 <= chance <= 100):
                raise ValueError(f"Invalid ghost spawn settings for {room}")
            if not maximum or not chance:
                continue
            enabled = True
            for x, y, w, h in self.plan["rooms"][room]:
                self.add("atmosphere", room, px(x), px(y), w*TILE, h*TILE, "room_ghost_spawn",
                         max_count=maximum, chance=chance)
        if enabled:
            for ghost in templates:
                self.fleeing_character(ghost, (0, 0), template=True)

    def unique_ghosts(self):
        stair_cells = {cell for stair in self.plan.get("stairs", []) for cell in cells(stair["at"])}
        for room, spec in self.suite.unique_ghosts.items():
            parts = self.plan["rooms"].get(room)
            if not parts:
                continue
            blocks = self.layers["collision"]["objects"] + [
                door for door in self.layers["entities"]["objects"] if door["type"] == "door"
            ]
            origin_x, origin_y = parts[0][:2]
            target_x, target_y = px(origin_x+spec["at"][0]), px(origin_y+spec["at"][1])
            entry_x, entry_y = (px(value) for value in self.plan["spawns"][room])

            def clear(x, y):
                return all(x+7 <= part["x"] or x-7 >= part["x"]+part["width"] or
                           y <= part["y"] or y-8 >= part["y"]+part["height"] for part in blocks)

            walkable = {}
            for (x, y), owner in self.owner.items():
                if owner != room or (x, y) in stair_cells:
                    continue
                feet_x, feet_y = px(x+.5), px(y+.75)
                if clear(feet_x, feet_y):
                    walkable[x, y] = (feet_x, feet_y)
            if not walkable:
                raise ValueError(f"No free floor in {room}")
            start = min(walkable, key=lambda tile: (walkable[tile][0]-entry_x)**2 + (walkable[tile][1]-entry_y)**2)
            queue, seen = [start], {start}
            candidates = []
            for x, y in queue:
                feet_x, feet_y = walkable[x, y]
                if (feet_x-entry_x)**2 + (feet_y-entry_y)**2 >= TILE**2:
                    candidates.append(((feet_x-target_x)**2 + (feet_y-target_y)**2, feet_x, feet_y))
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    next_tile = x+dx, y+dy
                    if next_tile in walkable and next_tile not in seen and clear(feet_x+dx*TILE/2, feet_y+dy*TILE/2):
                        seen.add(next_tile)
                        queue.append(next_tile)
            if not candidates:
                raise ValueError(f"No free tile for {spec['name']} in {room}")
            _, x, y = min(candidates)
            kind = spec["kind"]
            areas = [[px(left), px(top), w*TILE, h*TILE] for left, top, w, h in parts]
            self.add("entities", spec["id"], x-16, y-32, 32, 32, "character",
                     display_name=spec["name"], enemy_kind=kind, sprite=f"Monsters/{kind}_corridor.png",
                     miniboss_room=room, miniboss_areas=json.dumps(areas),
                     frame_width=64, frame_height=64, frames=8, fps=5, mansion_patrol=True,
                     foot_width=12, foot_height=6, solid=False)

    def combat(self, spec, origin_x, origin_y, unlit):
        x, y, w, h = spec["area"]
        settings = ({"ghost_profiles": json.dumps(spec["profiles"])} if "profiles" in spec else
                    {"weak_roster": spec.get("weak_roster", False)})
        self.add("atmosphere", spec["title"], px(origin_x+x), px(origin_y+y),
                 round(w*TILE), round(h*TILE), "combat_area",
                 retreat_spawn=spec["retreat_spawn"], **settings)
        for pack in spec.get("packs", []):
            x, y, w, h = pack["area"]
            if unlit:
                self.unlit_combat_sectors.append((origin_x+x, origin_y+y, w, h))
            settings = {"ambush": True} if pack.get("ambush") else {}
            self.add("atmosphere", pack["id"], px(origin_x+x), px(origin_y+y),
                     round(w*TILE), round(h*TILE), "ghost_pack", capacity=pack.get("capacity", 2), **settings)
        for monster in spec["monsters"]:
            x, y = monster["at"]
            left = px(origin_x+x) - 16
            top = px(origin_y+y) - 29
            kind = monster["kind"]
            patrol = {}
            if "patrol_to" in monster:
                patrol = dict(patrol_min_x=left, patrol_max_x=px(origin_x+monster["patrol_to"])-16,
                              patrol_speed=monster["speed"], patrol_phase=monster["phase"])
            self.add("entities", monster["id"], left, top, 32, 32, "character",
                     enemy_kind=kind, sprite=f"Monsters/{kind}_corridor.png",
                     frame_width=64, frame_height=64, frames=8, fps=5, mansion_patrol=True,
                     foot_width=12, foot_height=6, foot_offset=-3, depth_offset=-3, solid=False, **patrol)

    def actor(self, actor, anchor):
        if "template" in actor:
            template = self.suite.actors[actor["template"]]
            props = properties(template)
            w, h = template["width"], template["height"]
            identifier = actor.get("id", template["name"])
        else:
            identifier = actor["id"]
            w, h = self.suite.size(actor["sprite"])
            props = dict(sprite=actor["sprite"], frame_width=w, frame_height=h, frames=1,
                         display_name=actor["name"], foot_width=12, foot_height=8,
                         foot_offset=actor.get("foot_offset", 0), solid=True)
            props["depth_offset"] = props["foot_offset"]
        x, y = anchor
        if actor.get("intro"):
            props["courtyard_intro"] = True
        if "condition" in actor:
            props["story_condition"] = actor["condition"]
        if "vendor" in actor:
            props["shop_vendor"] = actor["vendor"]
        if "event" in actor:
            props["story_dialogue"] = actor["event"]
        if "scene" in actor:
            props["dialogue_scene"] = actor["scene"]
            props["dialogue_full_portrait"] = f"Visual-Novel/characters/{actor['character']}/poses/thigh-up-{actor['pose']}.png"
        if "lines" in actor or "variants" in actor:
            character = actor.get("character") or {
                "npc_redhead": "hoshi", "npc_mari": "mari", "npc_alpina": "alpina"
            }[actor["template"]]
            pose_prefix = f"Visual-Novel/characters/{character}/poses/thigh-up-"
            pose = actor.get("pose")
            if actor.get("lines") or pose:
                props["dialogue_full_portrait"] = (
                    f"{pose_prefix}{pose}.png" if pose else f"Visual-Novel/Legacy/dialogue/{character}.png"
                )
            portraits = [""]
            if not pose:
                portraits = [entry["portrait"] for entry in json.loads(props.get("dialogue", "[]"))] or [""]
            variants = dict(actor.get("variants", {}))
            if "lines" in actor:
                variants["dialogue"] = actor["lines"]
            for name, lines in variants.items():
                script = []
                for i, line in enumerate(lines):
                    entry = {"text": line} if isinstance(line, str) else line
                    fields = dict(text=entry["text"], portrait=portraits[min(i, len(portraits)-1)])
                    if "speaker" in entry:
                        fields["speaker"] = entry["speaker"]
                    if "pose" in entry:
                        fields["pose"] = f"{pose_prefix}{entry['pose']}.png"
                    script.append(fields)
                props[name] = json.dumps(script, ensure_ascii=False)
        self.add("entities", identifier, px(x)-w//2,
                 px(y)-h-props.get("foot_offset", 0), w, h, "character", **props)

    def interaction(self, item, x, y, **room_state):
        extras = {"prompt": item["name"], "interaction_distance": 17}
        if "dialogue" in item:
            extras["dialogue"] = json.dumps([{"text": line} for line in item["dialogue"]], ensure_ascii=False)
            extras["display_name"] = item["speaker"]
        if "condition" in item:
            extras["story_condition"] = item["condition"]
        if "vendor" in item:
            extras["shop_vendor"] = item["vendor"]
        if "fixture" in item:
            extras["story_fixture"] = item["fixture"]
        if "memory_cost" in item:
            extras["memory_cost"] = item["memory_cost"]
        if "text" in item:
            extras["message"] = item["text"]
        if item.get("clue"):
            extras["story_clue"] = True
        if "success" in item:
            extras["success_message"] = item["success"]
        if "target" in item:
            extras.update(target_room=item["target"], target_spawn=item["spawn"])
        kind = "inspect"
        if "repair" in item:
            kind = "repair"
            extras["repair_prop"] = item["repair"]
        elif "action" in item:
            kind = "courtyard_action"
            extras["courtyard_action"] = item["action"]
        elif "target" in item:
            kind = "transition"
        elif "artwork" in item:
            kind = "artwork"
            extras.update(artwork=item["artwork"], title=item["title"])
            if item.get("fullscreen"):
                extras["artwork_fullscreen"] = True
        return self.add("entities", item["id"], px(x)-3, px(y)-3, 6, 6, kind, **extras, **room_state)

    def power_cable(self, route, panel=None):
        condition = "entrance_power" if panel == 2 else "first_power"
        for index, (x, y) in enumerate(route):
            tile_index = (y + PAD) * self.width + x + PAD
            if ((x, y) in self.wall_cells or self.owner.get((x, y)) in (None, "#yard")
                    or not self.layers["floor"]["data"][tile_index]):
                raise ValueError(f"Power cable crosses a wall or leaves the house at {(x, y)}")
            adjacent = route[max(0, index-1):index] + route[index+1:index+2]
            terminal = len(adjacent) == 1
            if panel and terminal:
                adjacent.append((x, y+1 if index else y-1))
            ports = tuple(sorted((nx-x, ny-y) for nx, ny in adjacent))
            gid = self.atlas.tile(("power_cable", ports), lambda: power_cable_art(ports))
            self.tile("props_back", x, y, gid)
            directions = ((1, 0), (-1, 0), (0, 1), (0, -1))
            self.add("atmosphere", "Кабель", px(x+.5), px(y+.5), kind="cable",
                     ports=sum(1 << directions.index(port) for port in ports), story_condition=condition)
            room = self.suite.rooms.get(self.owner.get((x, y)), {})
            unlit = room.get("unlit", False) or any(
                left <= x+.5 < left+w and top <= y+.5 < top+h
                for left, top, w, h in self.unlit_combat_sectors)
            if (terminal or index % 4 == 0) and not unlit:
                self.add("lights", "Подсветка кабеля", px(x+.5), px(y+.5), kind="light",
                         color="#69d1d1", radius=31. if terminal else 24.,
                         intensity=1.15 if terminal else .62, story_condition=condition)

    def entrance_indicator(self, door, panel, terminal):
        _, door_x, door_y = door["at"]
        x, y = terminal
        outside = door_y + 2
        on_side = x >= door_x + door["length"] if panel == 1 else x < door_x
        if (y >= door_y or not on_side or
                (x, outside - 1) not in self.wall_cells or
                (x, outside) in self.wall_cells or self.owner.get((x, outside)) != "#yard"):
            raise ValueError(f"Panel {panel} must reach its side of the front door facade")
        # Mount the lens on the wall and cast light from just beyond its exterior edge.
        off, on = ("before_first_power", "first_power") if panel == 1 else ("before_full_power", "entrance_power")
        for state, condition, color, radius, intensity in (
                ("off", off, "#ff4a42", 32., .62),
                ("on", on, "#73ff9d", 68., 2.05)):
            self.add("lights", f"indicator_{panel}_{state}", px(x+.5), px(outside)-6,
                     kind="entrance_indicator", color=color, radius=radius, intensity=intensity,
                     shadow_origin_y=px(outside)+3, story_condition=condition)

    def entrance_threshold(self, door):
        _, x, y = door["at"]
        center = px(x + door["length"] / 2)
        top = px(y + 2) + 4
        for state, condition in (("off", "before_full_power"), ("on", "entrance_power")):
            stem = f"entrance_threshold_{state}"
            width, height = self.suite.pictures[stem].size
            self.add("props_depth", stem, center - width / 2, top, width, height, "sprite",
                     sprite=f"Locations/Courtyard/{stem}.png", story_condition=condition, depth_offset=-100)
        self.add("lights", "entrance_threshold", center, top + 3, kind="light", color="#90ffc0",
                 radius=64., radius_y=72., intensity=1.65, story_condition="entrance_power")

    def campaign_fixtures(self):
        if chase := self.plan.get("darkness_chase"):
            x, y, w, h = chase["at"]
            self.add("triggers", "darkness_chase", px(x), px(y), w*TILE, h*TILE, "darkness_corridor",
                     entry_end=px(chase["entry_end"]), escape_x=px(chase["escape_x"]), retry_spawn=chase["retry_spawn"])
        if cabinet := self.plan.get("cabinet"):
            door = next(door for door in self.plan["doors"] if door["id"] == cabinet["door"])
            self.kitchen_cabinet(cabinet, door)
        for notice_id, notice in self.plan.get("radio_messages", {}).items():
            portrait = notice["portrait"]
            if not (ROOT / "Assets" / portrait).is_file():
                raise ValueError(f"Unknown radio portrait for {notice_id}: {portrait}")
            script = [{"text": notice["text"], "portrait": portrait}]
            self.add("triggers", notice_id, 0, 0, kind="story_radio",
                     display_name=notice["speaker"], dialogue=json.dumps(script, ensure_ascii=False),
                     radio_sound=notice.get("sound", "radio_chirp"), radio_seconds=notice.get("seconds", 7.0),
                     radio_once=notice.get("once", False))

    def kitchen_cabinet(self, cabinet, door):
        x, y = map(px, cabinet["at"])
        parked_x, parked_y = map(px, cabinet["park"])
        axis, door_x, door_y = door["at"]
        width, height = (4*TILE, 4*TILE)
        door_left, door_right = px(door_x), px(door_x + door["length"])
        if (axis != "h" or not door.get("open_passage") or y != parked_y
                or not parked_x+width//2 < door_left
                or not x-width//2 <= door_left < door_right <= x+width//2):
            raise ValueError("The sliding cabinet must cover its doorway and park fully to its left")
        sprite, marks, trace = ("Locations/Courtyard/kitchen_cabinet.png", "Locations/Courtyard/kitchen_cabinet_floor.png",
                                "Locations/Courtyard/kitchen_cabinet_wall.png")
        mark_width = x - parked_x + width
        self.suite.generated_sprites.update({
            sprite: sliding_cabinet(),
            marks: cabinet_floor_wear(mark_width),
            trace: cabinet_wall_wear(),
        })
        self.add("props_depth", "Следы шкафа на паркете", parked_x-width//2, y-13, mark_width, TILE,
                 "sprite", sprite=marks, depth_offset=-TILE)
        self.add("props_depth", "След шкафа на стене", parked_x-width//2, px(door_y), width, 2*TILE,
                 "sprite", sprite=trace, depth_offset=-2*TILE)
        self.add("props_depth", "Выдвижной шкаф", x-width//2, y-height, width, height, "sprite",
                 sprite=sprite, slide_x=parked_x-x)
        # The closed doorway already blocks the threshold. Only the parked cabinet needs a floor collider.
        self.add("collision", "Выдвижной шкаф", parked_x-width//2+2, y-10, width-4, 10,
                 story_condition="cabinet_moved")

    def campaign_encounters(self):
        for encounter in self.plan.get("encounters", []):
            x, y, w, h = encounter["at"]
            self.add("atmosphere", encounter["id"], px(x), px(y), w*TILE, h*TILE, "encounter",
                     title=encounter["title"])
            activation = {"active_before_hoshi": True} if encounter.get("active_before_hoshi") else {}
            for enemy in encounter["monsters"]:
                ex, ey = enemy["at"]
                kind = enemy["kind"]
                self.add("entities", enemy["id"], px(ex)-16, px(ey)-29, 32, 32, "character",
                         enemy_kind=kind, sprite=f"Monsters/{kind}_corridor.png", encounter=encounter["id"],
                         frame_width=64, frame_height=64, frames=8, fps=5, mansion_patrol=True,
                         foot_width=12, foot_height=6, foot_offset=-3, depth_offset=-3, solid=False, **activation)

    def yard_clear(self, bounds):
        return all(self.owner.get(point) == "#yard" and point not in self.wall_cells
                   for point in cells(bounds))

    def yard_gate(self, name, at, size, stem, prompt):
        x, y = at
        w, h = size
        if not self.yard_clear((x, y, w, h)):
            raise ValueError(f"The iron gate must fit in the yard: {name}")
        closed, opened = f"Locations/Courtyard/{stem}_closed.png", f"Locations/Courtyard/{stem}_open.png"
        art_w, art_h = self.suite.size(closed)
        if art_w != w*TILE or art_h < h*TILE or self.suite.size(opened) != (art_w, art_h):
            raise ValueError(f"Invalid dimensions for the iron gate: {name}")
        self.add("entities", name, px(x), px(y), art_w, h*TILE, "door",
                 sprite_closed=closed, sprite_open=opened, sprite_rise=art_h-h*TILE,
                 starts_open=True, prompt=prompt, interaction_distance=18)

    def yard_features(self, yard):
        for index, fountain in enumerate(yard["fountains"]):
            x, y = fountain["at"] if isinstance(fountain, dict) else fountain
            footprint = fountain.get("size", FOUNTAIN_TILES) if isinstance(fountain, dict) else FOUNTAIN_TILES
            columns, rows = (footprint, footprint) if isinstance(footprint, int) else footprint
            tile_x, tile_y = x - columns//2, y - rows//2
            if not self.yard_clear((tile_x, tile_y, columns, rows)):
                raise ValueError(f"The fountain must fit on the courtyard tiles at {(x, y)}")
            left, top = px(tile_x), px(tile_y)
            w, h = columns * TILE, rows * TILE
            self.add("props_depth", "fountain" if index == 0 else f"fountain_{index+1}",
                     left, top, w, h, "sprite", sprite=self.suite.sized_picture("fountain", (w, h)),
                     footprint_width=columns, footprint_depth=rows,
                     footprint_x=left, footprint_y=top)
            self.add("collision", "Чаша фонтана", left, top, w, h)
            light = self.add("lights", "Лунный блик на фонтане", left+w/2, top+h/2, kind="light",
                             color="#9bbeca", radius=114., intensity=1.28)
            self.tag_detail(light, "yard/light", ["fountain", index], "light")
        if "altar" in yard:
            altar = yard["altar"]
            x, y = altar["at"]
            if not self.yard_clear((int(x)-1, int(y)-1, 2, 2)):
                raise ValueError("The altar must fit on the courtyard tiles")
            self.sprite({"asset": "Locations/Courtyard/altar.png", "feet": [1.5, 0.65]}, (x, y))
            gid = self.atlas.tile(("altar_stone",), altar_stone)
            for ring_x, ring_y in altar["ring"]:
                if not self.yard_clear((ring_x, ring_y, 1, 1)):
                    raise ValueError(f"The altar circle crosses a wall at {(ring_x, ring_y)}")
                self.tile("props_back", ring_x, ring_y, gid)
            light = self.add("lights", "Свет у алтаря", px(x), px(y-0.8), kind="light",
                             color="#c28d8d", radius=70., intensity=1.1)
            self.tag_detail(light, "yard/light", "altar", "light")
        for item in yard.get("props", []):
            self.placed_detail(item, "#yard", 0, 0)
        for actor in yard.get("actors", []):
            self.actor(actor, actor["at"])
        for axis, x, y, length in yard.get("fences", []):
            if axis not in ("h", "v") or length < 1:
                raise ValueError(f"Fence segments must run along a grid axis: {(axis, x, y, length)}")
            horizontal = axis == "h"
            for offset in range(0, length, 2):
                facing = "front" if horizontal else "side"
                fence = "cemetery_iron_fence_short" if offset+1 == length else "cemetery_iron_fence"
                item = {"furniture": fence, "facing": facing}
                self.floor_prop(item, "#yard", x + (offset if horizontal else 0), y + (0 if horizontal else offset))
        if "gate" in yard:
            self.yard_gate("yard_iron_gate", yard["gate"], (4, 1), "iron_gate", "Iron gate")
        if "side_gate" in yard:
            self.yard_gate("yard_veranda_gate", yard["side_gate"], (1, 2), "iron_gate_side", "Veranda gate")
        for x, y, color, radius, intensity in yard.get("lights", []):
            light = self.add("lights", "Свет во дворе", px(x), px(y), kind="light",
                             color=color, radius=float(radius), intensity=intensity)
            self.tag_detail(light, "yard/light", [x, y], "light")

    def stairs(self):
        for stair in self.plan.get("stairs", []):
            x, y, w, h = stair["at"]
            left, top = px(x), px(y)
            width, height = round(w*TILE), round(h*TILE)
            axis = stair.get("axis", "y")
            direction = stair["direction"]
            extras = {}
            if "restored_room" in stair:
                extras["restored_room"] = stair["restored_room"]
            if "condition" in stair:
                extras["story_condition"] = stair["condition"]
            if stair.get("hatch"):
                sprite = self.suite.sized_picture("stair_medical_down", (width, height))
                self.add("props_depth", stair["name"], left, top, width, height,
                         "sprite", sprite=sprite, depth_offset=-height-1)
                self.add("triggers", stair["name"], left, top, width, height, "stairs", direction=direction,
                         axis=axis, target_room=stair["target"], target_spawn=stair["spawn"], **extras)
                continue
            if stair.get("central"):
                sprite = f"{stair_art.ROOT}/central_{'up' if direction < 0 else 'down'}.png"
                self.suite.generated_sprites[sprite] = stair_art.central_stair(w, h, direction < 0)
                self.add("props_depth", stair["name"], left, top, width, height, "sprite",
                         sprite=sprite, depth_offset=-height-1)
                for edge in (left, left+width):
                    self.add("collision", "Перила лестницы", edge-1, top, 2, height)
                end = top if direction < 0 else top+height-2
                self.add("collision", "Торец лестничного марша", left, end, width, 2)
            elif material := stair.get("flight"):
                if axis != "x" or (width, height) != (stair_art.WIDTH, stair_art.HEIGHT):
                    raise ValueError(f"{stair['name']}: unexpected stair footprint")
                base, rail = stair_art.sprite_paths(material, direction < 0)
                art_height = stair_art.BOTTOM - stair_art.TOP
                self.add("props_depth", stair["name"], left, top+stair_art.TOP, width, art_height,
                         "sprite", sprite=base, depth_offset=-art_height)
                self.add("props_depth", "Ближние перила лестницы", left, top+stair_art.TOP,
                         width, art_height, "sprite", sprite=rail,
                         depth_offset=stair_art.FRONT+1-stair_art.BOTTOM)
                for edge in (stair_art.BACK, stair_art.FRONT):
                    self.add("collision", "Перила лестницы", left, top+edge-1, width, 2)
                far_end = left if direction < 0 else left+width-2
                self.add("collision", "Торец лестничного марша", far_end, top+stair_art.BACK,
                         2, stair_art.FRONT-stair_art.BACK)
                top += stair_art.BACK
                height = stair_art.FRONT-stair_art.BACK
                extras.update(stair_steps=stair_art.STEPS, stair_step_height=stair_art.STEP_HEIGHT,
                              stair_landing=stair_art.LANDING)
            else:
                if stair.get("sprite"):
                    approach = 1 if stair.get("landing_at_approach") else 0
                    self.sprite({"asset": stair["sprite"], "depth": -100}, (x+w/2, y+h+approach))
                if axis == "x":
                    for edge in (top, top+height):
                        self.add("collision", "Борт проёма лестницы", left, edge-1, width, 2)
                else:
                    for edge in (left, left+width):
                        self.add("collision", "Перила лестницы", edge-1, top, 2, height)
            self.add("triggers", stair["name"], left, top, width, height, "stairs", direction=direction,
                     axis=axis, target_room=stair["target"], target_spawn=stair["spawn"],
                     courtyard_intro=stair.get("intro", False), **extras)

    def room_atmosphere(self):
        for room, parts in self.plan["rooms"].items():
            spec = self.suite.rooms[room]
            if "vignette" in spec:
                for bounds in parts:
                    self.vignette(spec["name"], bounds, spec["vignette"])
        self.ghost_spawns()
        self.unique_ghosts()

    def build(self, routes=None):
        self.doors()
        self.floors()
        self.walls()
        self.collisions()
        deferred_rooms = routes.get("room_geometry", {}) if routes else {}
        self.room_content({room: parts for room, parts in self.plan["rooms"].items() if room not in deferred_rooms})
        for bends in self.plan.get("power_cable_branches", []):
            self.power_cable(power_cable_cells(bends))
        self.campaign_fixtures()
        self.campaign_encounters()
        for name, (x, y) in self.plan["spawns"].items():
            self.add("spawns", name, px(x), px(y))["point"] = True
        self.stairs()
        if "yard" in self.plan:
            self.yard_features(self.plan["yard"])
        if not deferred_rooms:
            self.room_atmosphere()
        self.player["floor_name"] = self.plan["title"]
        tilesets = [{"firstgid": 1, "source": "../Locations/Courtyard/terrain.tsj"}]
        if self.cemetery_terrain:
            tilesets.append({"firstgid": CEMETERY_TERRAIN, "source": "../Props/Sprites/tiles/cemetery/terrain.tsj"})
        room_names = self.plan["rooms"].keys() | deferred_rooms.keys()
        if any("clinical" in (self.suite.rooms[room]["floor"], self.suite.rooms[room].get("wall"))
               for room in room_names):
            tilesets.append({"firstgid": CLINICAL_TERRAIN, "source": "../Props/Sprites/tiles/clinical/terrain.tsj"})
        if any(self.suite.rooms[room].get(key) in ELECTRICAL_OFFSETS
               for room in self.plan["rooms"] for key in ("floor", "wall")):
            tilesets.append({"firstgid": ELECTRICAL_TERRAIN,
                             "source": "../Props/Sprites/tiles/electrical/terrain.tsj"})
        if "alpina" in self.plan["rooms"]:
            tilesets.append({"firstgid": ALPINA_TERRAIN, "source": "../Props/Sprites/tiles/alpina_cabin/terrain.tsj"})
        if any(self.suite.rooms[room].get(key) == MARI_ROOM
               for room in self.plan["rooms"] for key in ("floor", "wall")):
            tilesets.append({"firstgid": MARI_ROOM_TERRAIN, "source": f"../{MARI_ROOM_PATH}/terrain.tsj"})
        if any(self.suite.rooms[room].get("hoshi_tiles") for room in self.plan["rooms"]):
            tilesets.append({"firstgid": HOSHI_ROOM_TERRAIN, "source": f"../{HOSHI_ROOM_PATH}/terrain.tsj"})
        if any(self.suite.rooms[room].get(key) == HOSHI_KITCHEN
               for room in self.plan["rooms"] for key in ("floor", "wall")):
            tilesets.append({"firstgid": KITCHEN_TERRAIN, "source": "../Props/Sprites/tiles/kitchen/terrain.tsj"})
        if any(self.suite.rooms[room].get(key) in GREENHOUSE_OFFSETS
               for room in self.plan["rooms"] for key in ("floor", "wall")):
            tilesets.append({"firstgid": GREENHOUSE_TERRAIN, "source": f"../{GREENHOUSE_TILESET}"})
        if any(self.suite.rooms[room].get("gallery_surfaces") for room in self.plan["rooms"]):
            tilesets.append({"firstgid": GALLERY_TERRAIN, "source": f"../{gallery_art.GALLERY}/terrain.tsj"})
        tilesets.extend([
            {"firstgid": 2048, "source": "../Props/Mansion-Props/carpets.tsj"},
            {"firstgid": FURNITURE_ATLAS, "source": "../Props/Mansion-Props/sprites.tsj"},
        ])
        return {
            "version": "1.10", "tiledversion": "1.11.0", "type": "map", "orientation": "orthogonal",
            "renderorder": "right-down", "infinite": False, "tilewidth": TILE, "tileheight": TILE,
            "width": self.width, "height": self.height, "nextlayerid": len(self.layers) + 1,
            "nextobjectid": self.next_object, "properties": tiled_properties({
                **self.player, map_editing.WALL_MOUNTS_PROPERTY: "".join(
                    "1" if self.wall_types.get((x-PAD, y-PAD)) == "wall_mountable" else "0"
                    for y in range(self.height) for x in range(self.width)
                ),
            }),
            "tilesets": tilesets,
            "layers": list(self.layers.values()),
        }


class Suite:
    def __init__(self):
        self.out = {}
        self.pictures = courtyard_art()
        with Image.open(ASSETS / "Locations/Garden/props/old_tree.png") as source:
            tree = source.convert("RGBA")
        tree.putalpha(tree.getchannel("A").point(lambda alpha: 255 if alpha >= 128 else 0))
        self.pictures["old_tree"] = tree
        self.clinical_atlas, self.clinical_metadata = clinical_tileset()
        self.cabin_atlas, self.cabin_metadata = cabin_tileset()
        self.electrical_atlas, self.electrical_metadata = electrical_tileset()
        self.generated_sprites = stair_art.stair_sprites() | library_art() | library_radio_sprites() | ring_sprites()
        self.gallery_atlas, self.gallery_metadata, self.gallery_bands = gallery_art.terrain()
        gallery_images, self.gallery_mounts = gallery_art.wall_objects()
        self.generated_sprites.update(gallery_images)
        self.generated_sprites[f"{gallery_art.GALLERY}/tendrils.png"] = gallery_art.tendril_sheet()
        self.generated_sprites.update({
            "Architecture/bar_gate/closed.png": bar_gate_art(opened=False),
            "Architecture/bar_gate/open.png": bar_gate_art(opened=True),
            "Props/Sprites/objects/outdoor_chest/front.png": outdoor_chest_art(),
        })
        self.exterior_tiles = exterior_wall_tiles()
        self.plans = read(SOURCE / "layout.json")["maps"]
        self.plan_routes = read(SOURCE / "plan-routes.json")
        for name, routes in self.plan_routes.items():
            plan = self.plans[name]
            for stair in plan.get("stairs", []):
                stair.update(routes.get("stairs", {}).get(stair["name"], {}))
            plan["spawns"].update(routes.get("spawns", {}))
            if "cabinet" in routes:
                plan.pop("cabinet", None)
            if "power_cable_branches" in routes:
                plan.pop("power_cable_branches", None)
        ground_id, upper_id = "mansion_courtyard_320", "mansion_courtyard_attic_320"
        self.plans[upper_id]["radio_messages"] = self.plans[ground_id]["radio_messages"]
        for origin_id, target_id in ((ground_id, upper_id), (upper_id, ground_id)):
            origin, target = self.plans[origin_id], self.plans[target_id]
            for stair in origin["stairs"]:
                if stair["target"] != target_id:
                    continue
                if stair["spawn"] not in target["spawns"]:
                    raise ValueError(f"{stair['name']}: unknown landing on {target_id}")
                returns = [other for other in target["stairs"] if other["target"] == origin_id
                           and other.get("flight") == stair.get("flight")
                           and other.get("central") == stair.get("central")
                           and other.get("axis", "y") == stair.get("axis", "y")
                           and other["direction"] == -stair["direction"]]
                if len(returns) != 1:
                    raise ValueError(f"{stair['name']}: expected a return flight on {target_id}")
        self.unique_ghosts = read(SOURCE / "unique_ghosts.json")
        self.pictures["open_v"] = side_doorway("door", opened=True)
        self.pictures["entrance_threshold_off"] = entrance_threshold_art(False)
        self.pictures["entrance_threshold_on"] = entrance_threshold_art(True)
        for style in FRONT_DOOR_COLORS:
            self.pictures[open_door_stem("h", style)] = front_doorway(style, opened=True)
            self.pictures[f"{style}_h"] = front_doorway(style)
        for length in (2, 3, 4):
            w, h = length*TILE, 2*TILE
            suffix = "" if length == 2 else f"_{w}x{h}"
            self.pictures[f"paneled_h{suffix}"] = paneled_doorway(w)
            self.pictures[f"open_h{suffix}"] = paneled_doorway(w, opened=True)
            for level in (1, 2):
                self.pictures[f"lock_{level}_{length}"] = lock_sheet(w, level)
        appearances = {(door["art"], door["at"][0])
                       for plan in self.plans.values() for door in plan.get("doors", []) if "art" in door}
        for art, axis in sorted(appearances):
            if axis == "v":
                self.pictures[f"{art}_v"] = side_doorway(art)
            elif art in FRONT_DOOR_STYLES:
                self.pictures[f"{art}_h"] = front_doorway(FRONT_DOOR_STYLES[art], barricade=art)
        self.rooms = {path.stem: read(path) for path in (SOURCE / "rooms").glob("*.json")}
        catalog = read(ASSETS / "Props/Sprites/catalog.json")
        self.furniture = catalog["objects"]
        self.floor_objects = catalog["floor_objects"]
        self.mounted = {category: catalog[f"{category}s"]
                        for category in ("wall_object", "hanging_object")}
        self.add_mari_catalog()
        self.add_hoshi_catalog()
        self.mounted["wall_object"].update(self.gallery_mounts)
        rubble_catalog = ASSETS / "Props/Rubble/catalog.json"
        if rubble_catalog.is_file():
            self.furniture.update(read(rubble_catalog))
        self.old_map = read(ASSETS / "Maps/mansion_mari_320.tmj")
        layers = {layer["name"]: layer for layer in self.old_map["layers"]}
        self.fixtures = {properties(obj)["catalog_id"]: obj for obj in layers["props_depth"]["objects"]
                         if obj["type"] == "atlas_sprite"}
        self.actors = {obj["name"]: obj for obj in layers["entities"]["objects"]
                       if obj["type"] == "character" and not properties(obj).get("mansion_patrol")}

    def add_mari_catalog(self):
        catalog = read(ASSETS / MARI_ROOM_PATH / "catalog.json")
        tileset = read(ASSETS / MARI_ROOM_PATH / catalog["terrain"])
        self.mari_tiles = {}
        self.mari_art_paths = {ASSETS / MARI_ROOM_PATH / tileset["image"]}
        for tile in tileset["tiles"]:
            props = properties(tile)
            key = (props["material"], props["variant"], props["facing"])
            self.mari_tiles[key] = MARI_ROOM_TERRAIN + tile["id"]
        for category, destination in (("objects", self.furniture), ("floor_objects", self.floor_objects),
                                      ("wall_objects", self.mounted["wall_object"])):
            entries = mari_room_entries(catalog, category)
            destination.update(entries)
            self.mari_art_paths.update(ASSETS / view["sprite"] for entry in entries.values()
                                       for view in entry["views"].values())

    def add_hoshi_catalog(self):
        catalog = read(ASSETS / HOSHI_ROOM_PATH / "catalog.json")
        tileset = read(ASSETS / HOSHI_ROOM_PATH / catalog["tileset"])
        self.hoshi_tiles = {tile["id"]: properties(tile)["surface"] for tile in tileset["tiles"]}
        for category, destination in (("objects", self.furniture), ("floor_objects", self.floor_objects),
                                      ("wall_objects", self.mounted["wall_object"])):
            destination.update(hoshi_room_entries(catalog, category))

    def size(self, path):
        if path in self.generated_sprites:
            return self.generated_sprites[path].size
        if path.startswith("Locations/Courtyard/"):
            return self.pictures[Path(path).stem].size
        with Image.open(ASSETS / path) as picture:
            return picture.size

    def greenhouse_tile(self, index):
        atlas_path = (ASSETS / GREENHOUSE_TILESET).with_suffix(".png")
        with Image.open(atlas_path) as atlas:
            columns = atlas.width // TILE
            x, y = index % columns * TILE, index // columns * TILE
            return atlas.crop((x, y, x + TILE, y + TILE)).convert("RGBA")

    def sized_picture(self, stem, size):
        picture = self.pictures[stem]
        if picture.size != size:
            stem = f"{stem}_{size[0]}x{size[1]}"
            if stem not in self.pictures:
                self.pictures[stem] = picture.resize(size, Image.Resampling.NEAREST)
        return f"Locations/Courtyard/{stem}.png"

    def build(self):
        atlas = TileAtlas()
        maps, plans = {}, []
        snapshot = SOURCE / "abstract-plan.json"
        edited_floors = map_editing.load_plan_snapshot(snapshot)
        for name, plan in self.plans.items():
            routes = self.plan_routes.get(name)
            builder = CourtyardMap(plan, self, atlas, self.old_map)
            room = builder.build(routes)
            source = ASSETS / "Maps" / f"{name}.tmj"
            maps[name] = (source, room)
            playable_doors = builder.apply_plan_tiles(edited_floors[name], routes, room) if routes else None
            map_editing.apply_details(source.with_suffix(".details.json"), room)
            if name in map_editing.MAPS:
                plan = map_editing.abstract_floor(name, builder, room, PAD)
                if playable_doors is not None:
                    plan["doors"] = [{"id": door["id"], "at": door["at"], "length": door["length"],
                                      "type": door["plan_type"]} for door in playable_doors]
                    plan["pixels"] = edited_floors[name]["pixels"]
                    plan["labels"] = edited_floors[name]["labels"]
                plans.append(plan)
        plans.sort(key=lambda floor: floor["floor"])
        revision, browser_plan = map_editing.browser_plan(plans)
        self.out[ASSETS / "Maps/editor-plan.js"] = browser_plan
        for name, (source, room) in maps.items():
            room["properties"].extend(tiled_properties({"vz_editor_map": name, "vz_plan_revision": revision}))
            self.out[source] = encode(room)
        terrain, tiles = atlas.finish()
        self.pictures["terrain"] = terrain
        self.out[ASSETS / "Locations/Courtyard/terrain.tsj"] = encode(tiles)
        palette = set()
        for path in self.mari_art_paths:
            with Image.open(path) as art:
                palette.update((r,g,b) for _, (r,g,b,a) in art.getcolors(art.width*art.height) if a)
        images = {f"Locations/Courtyard/{name}.png": art for name, art in self.pictures.items()}
        images["Props/Sprites/tiles/clinical/terrain.png"] = self.clinical_atlas
        images["Props/Sprites/tiles/alpina_cabin/terrain.png"] = self.cabin_atlas
        images["Props/Sprites/tiles/electrical/terrain.png"] = self.electrical_atlas
        images[f"{gallery_art.GALLERY}/terrain.png"] = self.gallery_atlas
        for path, art in (images | self.generated_sprites).items():
            palette.update((r,g,b) for _, (r,g,b,a) in art.getcolors(art.width*art.height) if a)
            buffer = io.BytesIO()
            art.save(buffer, format="PNG", optimize=True)
            self.out[ASSETS / path] = buffer.getvalue()
        self.out[ASSETS / "Props/Sprites/tiles/clinical/terrain.tsj"] = encode(self.clinical_metadata)
        self.out[ASSETS / "Props/Sprites/tiles/alpina_cabin/terrain.tsj"] = encode(self.cabin_metadata)
        self.out[ASSETS / "Props/Sprites/tiles/electrical/terrain.tsj"] = encode(self.electrical_metadata)
        self.out[ASSETS / gallery_art.GALLERY / "terrain.tsj"] = encode(self.gallery_metadata)
        self.out[ASSETS / gallery_art.GALLERY / "catalog.json"] = encode({"wall_objects": self.gallery_mounts})
        gpl = "GIMP Palette\nName: Courtyard\nColumns: 8\n"
        gpl += "".join(f"{r:3d} {g:3d} {b:3d}\n" for r,g,b in sorted(palette))
        self.out[ASSETS / "Palettes/courtyard.gpl"] = gpl.encode()
        for name, audio in library_radio_sounds().items():
            self.out[ROOT / "Assets" / "SFX" / name] = audio
        return self.out


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="compare generated resources without writing")
    args = parser.parse_args()
    paths = Suite().build()
    if args.check:
        mismatched = [path.relative_to(ROOT) for path, data in paths.items()
                      if not path.is_file() or path.read_bytes() != data]
        if mismatched:
            parser.exit(1, "Regenerate courtyard resources:\n" +
                        "\n".join(str(path) for path in mismatched) + "\n")
    else:
        for path, data in paths.items():
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
    print(f"{'Verified' if args.check else 'Built'} {len(paths)} courtyard resources")


if __name__ == "__main__":
    main()
