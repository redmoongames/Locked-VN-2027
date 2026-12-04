"""Pixel tiles and investigation props for Alpina's cabin."""

import random

from PIL import Image, ImageDraw

from mari_wing_art import Furniture, FurnitureView, TILE, image


INK = "#211c24"
WOOD_DARK = "#392d30"
WOOD = "#5c4440"
WOOD_LIGHT = "#8c6654"
PAPER_DARK = "#a29276"
PAPER = "#cdbe9c"
PAPER_LIGHT = "#e4d7b6"
PENCIL = "#645f65"
WINE_DARK = "#663b49"
WINE = "#a05460"
WINE_LIGHT = "#cd7880"
BRASS = "#b29a6c"
STEEL = "#8e9ba1"


# Column order follows the variations used in the courtyard wall generator.
EXTERIOR_MODULES = ("plain", "weathered", "cracked", "worn", "left_end", "right_end")
CABIN_COLUMNS = 8
FLOOR_ROW, INNER_ROW, OUTER_ROW = 0, 1, 3


def cabin_floor(variant):
    art, d = image((TILE, TILE))
    rng = random.Random(170 + variant)
    for number, y in enumerate(range(0, TILE, 4)):
        fill = ("#47383a", "#483c3c", "#504044")[(number + variant) % 3]
        d.rectangle((0, y, 15, y+2), fill=fill)
        d.line((0, y+3, 15, y+3), fill="#31282f")
        x = (2 + 5*number + 3*variant) % 15
        d.line((x, y, x, y+2), fill="#352b31")
        start = rng.randrange(1, 12)
        d.line((start, y, start+3, y), fill="#59474a")
        if number == variant:
            d.point((14, y+2), fill="#6b5450")
    return art


def cabin_wall(variant):
    art, d = image((TILE, 2*TILE))
    d.rectangle((0, 0, 15, 31), fill="#48434c")
    d.rectangle((0, 0, 15, 2), fill="#3a343d")
    for x, y, n in ((2, 4, 6), (11, 9, 3), (3, 16, 5), (10, 21, 4)):
        offset = (x + 3*variant) % 10
        d.line((offset, y, offset+n, y), fill="#514a52")
    if variant in (1, 3):
        tear = [(0, 3), (5, 5), (7, 11), (4, 16), (5, 19), (2, 23), (0, 23)]
        if variant == 3:
            tear = [(15-x, min(y+3, 23)) for x, y in tear]
        d.polygon(tear, fill="#675a54", outline="#37313b")
        d.line((tear[1], tear[2], tear[3]), fill="#8a7364")
    if variant == 2:
        d.line((12, 4, 12, 10, 8, 14, 8, 20, 6, 22), fill="#302b35")
        d.line((9, 14, 5, 15, 2, 19), fill="#38313b")
    d.rectangle((0, 24, 15, 30), fill="#4c393d")
    d.line((0, 24, 15, 24), fill="#77605a")
    d.line((0, 27, 15, 27), fill="#3a2f36")
    d.line((0, 31, 15, 31), fill="#2a242d")
    return art


def siding(module):
    art, d = image((TILE, 2*TILE))
    for i, x in enumerate((0, 4, 8, 12)):
        base = ("#504944", "#59514a", "#494844", "#564b45")[i]
        d.rectangle((x, 0, x+3, 24), fill=base)
        d.line((x, 0, x, 24), fill="#363539")
        d.line((x+1, 2, x+1, 19), fill="#6b5d52")
        d.point((x+2, 4 + 3*(i % 3)), fill="#2b2c31")
    if module in ("weathered", "worn"):
        for x, top in ((2, 17), (6, 13), (11, 15), (14, 7)):
            y = top + (4 if module == "worn" else 0)
            d.line((x, y, x, 24), fill="#5b5c51")
            d.point((x+1, y+2), fill="#746959")
    if module == "cracked":
        d.line((10, 6, 8, 11, 8, 14, 6, 17, 7, 23), fill="#292932")
        d.line((9, 12, 6, 12, 4, 14), fill="#363236")
    if module in ("left_end", "right_end"):
        x = 0 if module == "left_end" else 12
        d.rectangle((x, 0, x+3, 24), fill="#594439")
        d.line((x+1, 0, x+1, 23), fill="#8a6c53")
        for y in (4, 18):
            d.point((x+2, y), fill="#292832")
    d.rectangle((0, 25, 15, 31), fill="#393940")
    d.line((0, 25, 15, 25), fill="#686365")
    d.line((0, 29, 15, 29), fill="#272b36")
    d.line((6, 26, 6, 28), fill="#2e2f39")
    d.line((11, 30, 11, 31), fill="#2e2f39")
    return art


def cabin_tileset():
    columns, rows = CABIN_COLUMNS, 5
    atlas, _ = image((columns*TILE, rows*TILE))
    tiles = []

    def put(tile, column, row, name):
        atlas.paste(tile, (column*TILE, row*TILE))
        tiles.append({"id": row*columns+column, "properties": [
            {"name": "material", "type": "string", "value": name},
        ]})

    for col in range(4):
        put(cabin_floor(col), col, FLOOR_ROW, "cabin_floor")
    for row, name, variants in (
        (INNER_ROW, "cabin_inside", [cabin_wall(v) for v in range(4)]),
        (OUTER_ROW, "cabin_outside", [siding(v) for v in EXTERIOR_MODULES]),
    ):
        for col, face in enumerate(variants):
            for course in range(2):
                put(face.crop((0, course*TILE, TILE, (course+1)*TILE)), col, row+course, name)
    metadata = {"type": "tileset", "name": "Alpina cabin", "tilewidth": TILE,
                "tileheight": TILE, "columns": columns, "tilecount": columns*rows,
                "image": "terrain.png", "imagewidth": atlas.width, "imageheight": atlas.height,
                "tiles": tiles}
    return atlas, metadata


def paper(d, x, y, w, h, color=PAPER, turn=0, plan=False):
    right, foot = x+w-1, y+h-1
    corners = [(x+turn, y), (right+turn, y+1), (right-turn, foot), (x-turn, foot-1)]
    d.polygon([(cx+1, cy+1) for cx, cy in corners], fill=INK)
    d.polygon(corners, fill=color)
    d.line((x+turn, y, right+turn-1, y+1), fill=PAPER_LIGHT)
    if plan:
        d.line((x+2, y+2, x+2, foot-2, right-2, foot-2, right-2, y+3, x+5, y+3), fill=PENCIL)
        d.line((x+4, foot-3, x+4, y+5, right-4, y+5), fill=WINE_DARK)
        d.point((right-2, foot-2), fill=WINE_LIGHT)
    else:
        for line in range(y+3, foot, 2):
            d.line((x+2, line, max(x+2, right-2-line%3), line), fill=PENCIL)
    d.point((right-turn, foot), fill=PAPER_DARK)


def investigation_board():
    art, d = image((80, 32))
    d.polygon(((2, 3), (77, 2), (78, 28), (3, 30)), fill=WOOD_DARK, outline=INK)
    d.line((2, 3, 77, 2), fill=WOOD_LIGHT)
    for y in (9, 16, 23):
        d.line((4, y, 75, y-1), fill=WOOD)
    for i, (x, y, w, h, tilt) in enumerate(((5, 6, 10, 12, 1), (13, 17, 10, 9, -1),
            (21, 5, 21, 18, -1), (36, 8, 21, 19, 1), (59, 5, 13, 13, -1),
            (57, 19, 10, 8, 1), (69, 14, 6, 12, 0))):
        paper(d, x, y, w, h, PAPER_DARK if i in (0, 4) else PAPER, tilt, i in (2, 3))
    for route in ((9, 8, 23, 12, 31, 16, 51, 22, 64, 10, 72, 17), (18, 19, 31, 16, 44, 13, 62, 22)):
        d.line(route, fill=WINE)
        for x, y in zip(route[::2], route[1::2]):
            d.point((x, y), fill=WINE_LIGHT)
    d.ellipse((48, 18, 54, 24), outline=WINE_DARK)
    return art


def repeat_photos():
    art, d = image((48, 32))
    d.line((2, 5, 18, 8, 34, 8, 45, 4), fill=WINE)
    for i, (x, y) in enumerate(((3, 8), (17, 10), (32, 7))):
        d.rectangle((x, y, x+10, y+14), fill=PAPER_DARK, outline=INK)
        d.rectangle((x+1, y+1, x+9, y+10), fill="#41494f")
        d.line((x+2, y+9, x+2, y+4, x+8, y+4, x+8, y+9), fill=STEEL)
        door = x+4+i
        d.rectangle((door, y+5, door+1, y+9), fill=INK)
        d.point((x+5, y+12), fill=WINE_DARK)
        d.line((x+4, y-2, x+4, y+1), fill=BRASS)
    paper(d, 18, 23, 14, 6, PAPER_DARK, 1)
    return art


def tallies():
    art, d = image((16, 32))
    for top, left, count in ((4, 2, 4), (13, 5, 3), (19, 2, 4)):
        for col in range(count):
            x = left+2*col
            d.line((x, top, x-1, top+4), fill=PAPER_DARK)
        if count == 4:
            d.line((left-1, top+3, left+7, top+1), fill=WINE_LIGHT)
    d.line((8, 27, 12, 27, 10, 25), fill=WINE)
    return art


def recorder(d, x, y):
    d.rounded_rectangle((x, y, x+11, y+7), radius=1, fill="#34353f", outline=INK)
    d.line((x+2, y+1, x+9, y+1), fill=STEEL)
    d.rectangle((x+2, y+3, x+7, y+5), fill="#151c27")
    d.point((x+3, y+4), fill=BRASS)
    d.point((x+6, y+4), fill=BRASS)
    d.point((x+9, y+3), fill=WINE_LIGHT)


def desk(view):
    for x, y in ((2, 4), (43, 4), (2, 23), (43, 23)):
        view.block((x, y, x+2, y+2), 0, 13, WOOD_LIGHT, WOOD_DARK)
    view.block((1, 3, 46, 28), 12, 16, WOOD_LIGHT, WOOD)
    view.surface((2, 4, 45, 27), 16, WOOD, WOOD_DARK)
    left, top, right, bottom = view.bounds((4, 6, 43, 26), 16)
    width = right-left
    paper(view.draw, left+2, top+2, max(10, width//2), 9, PAPER, 1, True)
    paper(view.draw, left+5, top+6, 9, 6, PAPER_DARK, -1)
    recorder(view.draw, right-11, bottom-8)
    view.draw.line((right-12, bottom-5, right-16, bottom-4, right-15, bottom-1), fill=INK)
    view.draw.point((right-2, top+2), fill=WINE_LIGHT)
    view.draw.point((right-5, top+4), fill=PAPER_DARK)


def tape_case(view):
    view.block((3, 2, 29, 13), 1, 9, WOOD_LIGHT, WOOD_DARK)
    view.surface((4, 3, 28, 12), 9, INK, WOOD_LIGHT)
    for x in (4, 10, 16, 22):
        view.surface((x, 4, x+4, 11), 9, PENCIL, INK)
        view.surface((x+1, 5, x+3, 8), 9, PAPER_DARK if x != 16 else PAPER)
        view.surface((x+2, 6, x+3, 7), 9, WINE_LIGHT)


def talisman(kind, side):
    width, length = ((1, 2) if side else (2, 1)) if kind == "wire" else (1, 1)
    art, d = image((width*TILE, length*TILE+25))
    x, y = art.width//2, art.height-13
    d.ellipse((x-6, y+5, x+6, y+10), fill="#1d262b")
    for ox, oy in ((-4, 6), (3, 5), (-1, 7)):
        d.line((x+ox, y+oy, x+ox+2, y+oy-3), fill="#49544b")
    for path in ((x-2, y+7, x-1, y-16, x-4, y-25), (x+2, y+5, x, y-17, x+5, y-21)):
        d.line(path, fill=INK, width=3)
        d.line(path, fill=WOOD_LIGHT)
    if kind == "wire":
        span = 5 if side else 12
        d.line((x-span, y-17, x, y-22, x+span, y-17, x, y-11, x-span, y-17), fill=STEEL)
        d.line((x-span+1, y-16, x, y-20, x+span-1, y-16), fill="#5b6d72")
        d.ellipse((x-2, y-19, x+2, y-15), fill=INK, outline=BRASS)
        d.line((x+span-1, y-15, x+span-3, y-7), fill=WINE_LIGHT)
    if kind == "cloth":
        d.polygon(((x-5, y-17), (x+6, y-19), (x+4, y-8), (x+1, y-11), (x-2, y-5)),
                  fill=WINE_DARK, outline=INK)
        d.line((x-5, y-17, x+5, y-18), fill=WINE_LIGHT)
        d.line((x+2, y-16, x+1, y-11, x-1, y-8), fill=WINE)
    if kind == "keys":
        d.line((x-6, y-19, x+5, y-17, x+5, y-13), fill=STEEL)
        for ox, oy in ((-4, -15), (0, -12), (4, -15)):
            d.ellipse((x+ox-1, y+oy-1, x+ox+1, y+oy+1), outline=BRASS)
            d.line((x+ox, y+oy+1, x+ox, y+oy+4, x+ox+1, y+oy+4), fill=BRASS)
    tag = x-5 if side else x+1
    d.line((x, y-15, tag+2, y-11, tag+2, y-9), fill=WINE_LIGHT)
    d.rectangle((tag, y-9, tag+3, y-5), fill=PAPER_DARK, outline=INK)
    d.line((tag+1, y-8, tag+2, y-8), fill=PAPER_LIGHT)
    return art, (width, length)


def floor_art(kind):
    cols, rows = {"scraps": (1, 1), "scatter": (2, 2), "plans": (3, 2), "chalk": (1, 1),
                  "cassette": (1, 1), "false_door": (3, 3)}[kind]
    art, d = image((cols*TILE, rows*TILE))
    if kind == "chalk":
        d.line((3, 10, 6, 10, 11, 6, 8, 6), fill=PAPER_DARK)
        d.line((11, 6, 11, 10), fill=PAPER)
        d.point((5, 13), fill="#827d77")
    elif kind == "false_door":
        chalk = "#a49282"
        d.line((9, 39, 9, 9, 32, 9, 32, 23), fill=chalk)
        d.line((8, 39, 8, 8, 31, 8), fill=PAPER_DARK)
        d.line((11, 39, 21, 39, 27, 38), fill=chalk)
        d.line((32, 39, 40, 35, 40, 15, 32, 9), fill=WINE)
        d.line((31, 34, 28, 27, 24, 23, 18, 19, 13, 19), fill=chalk)
        d.line((16, 16, 13, 19, 16, 22), fill=PAPER)
        for x, y in ((9, 15), (9, 30), (32, 9), (37, 37)):
            d.line((x-2, y+1, x+2, y-1), fill=BRASS)
        paper(d, 1, 34, 8, 7, PAPER_DARK, 1)
        paper(d, 32, 24, 11, 9, PAPER, -1, True)
    elif kind == "cassette":
        d.rectangle((3, 5, 12, 11), fill=INK)
        d.rectangle((4, 6, 11, 8), fill=PAPER_DARK)
        d.line((5, 7, 10, 7), fill=WOOD_DARK)
        d.point((10, 6), fill=WINE_LIGHT)
        d.line((10, 11, 13, 12, 12, 14), fill=PENCIL)
    else:
        sheets = {
            "scraps": ((4, 5, 6, 5, 0), (8, 9, 4, 4, 1)),
            "scatter": ((3, 6, 8, 8, 1), (19, 3, 6, 6, 1), (16, 13, 9, 7, -1),
                        (23, 24, 5, 5, 0), (4, 22, 7, 6, 1), (12, 26, 4, 4, 0)),
            "plans": ((2, 7, 12, 8, -1), (11, 13, 14, 11, 1), (22, 8, 13, 10, -1),
                      (33, 15, 10, 7, 1), (29, 23, 9, 6, 0), (6, 25, 7, 4, 0)),
        }
        for index, (x, y, w, h, turn) in enumerate(sheets[kind]):
            paper(d, x, y, w, h, (PAPER, PAPER_DARK, PAPER)[index % 3], turn,
                  kind == "plans" and index < 3)
        if kind == "plans":
            d.line((14, 21, 26, 15, 33, 16), fill=WINE)
    return art


def cabin_props():
    furniture = {}
    for key, name, width, depth, rise, draw in (
        ("alpina_recording_desk", "Стол с диктофоном и планами", 3, 2, 17, desk),
        ("alpina_tape_case", "Ящик с подписанными кассетами", 2, 1, 10, tape_case),
    ):
        spec = Furniture(name, width, depth, rise)
        views = {}
        for facing, side in (("front", False), ("side", True)):
            cols, rows = spec.floor(side)
            art, paint = image((cols*TILE, rows*TILE+rise))
            draw(FurnitureView(paint, spec, side))
            views[facing] = (art, (cols, rows))
        furniture[key] = (name, views)
    for kind, name in (("cloth", "Талисман с винным лоскутом"), ("keys", "Талисман со старыми ключами"),
                       ("wire", "Талисман с проволочным глазом")):
        furniture[f"alpina_talisman_{kind}"] = (name, {"front": talisman(kind, False), "side": talisman(kind, True)})

    floor = {}
    for kind, name in (("scraps", "Обрывки записей"), ("scatter", "Разбросанные листы"),
                       ("plans", "Забракованные планы"), ("chalk", "Меловая отметка"),
                       ("cassette", "Кассета с оборванной лентой"),
                       ("false_door", "Обведённый мелом дверной проём")):
        art = floor_art(kind)
        side = art.transpose(Image.Transpose.ROTATE_270)
        floor[f"alpina_{kind}"] = (name, {facing: (pic, (pic.width//TILE, pic.height//TILE))
                                        for facing, pic in (("front", art), ("side", side))})
    return {"objects": furniture, "floor_objects": floor, "wall_objects": {
        "alpina_investigation_board": ("Доска с двумя версиями особняка", {"5x2": (investigation_board(), (5, 2))}),
        "alpina_repeat_photos": ("Три снимка одной двери", {"3x2": (repeat_photos(), (3, 2))}),
        "alpina_tallies": ("Зарубки на стене", {"1x2": (tallies(), (1, 2))}),
    }}
