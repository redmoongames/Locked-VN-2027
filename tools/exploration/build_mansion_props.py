#!/usr/bin/env python3
"""Build the native proposal atlas and playable map from the generated turnaround sheets."""

import argparse
from copy import deepcopy
import json
from math import hypot
from pathlib import Path
import random

from PIL import Image, ImageDraw, ImageEnhance, ImageOps

from build_hoshi_repairs import install as install_hoshi_repairs
from build_hoshi_kitchen import build as build_hoshi_kitchen
from mansion_carpets import build_tileset as build_carpet_tileset, rectangle_tile_ids
from mansion_patrols import add_patrols
from mansion_stairs import FLIGHTS, save_art as save_stair_art

ROOT = Path(__file__).resolve().parents[2]
EXPLORATION = ROOT / "assets" / "exploration"
OUTPUT = EXPLORATION / "mansion_props"
ROOMS = EXPLORATION / "rooms"
TILE = 16
ATLAS_WIDTH = 1024
CARPET_GID = 2048
ATLAS_GID = 4096
VIEWS = ("front", "right", "left")
ROOM_NAMES = {
    "hall": "Холл", "mari": "Столовая Мари", "hoshi": "Спальня Хоши",
    "alpina": "Архив Альпины", "service": "Служебный ход",
}
SIDES_IN_GAME = {"shadow-screen", "card_index", "coat_rack"}
SUPPORTS = {
    "portrait_deck": ("table", 10),
    "card_lamp": ("table", 1), "card_case": ("table", 6),
    "two_saucers": ("counter", 19), "folded_napkins": ("counter", 19),
    "display_china": ("display_cabinet", 24), "cold_tea": ("bedside_table", 14),
    "hanging_cardigan": ("bedroom_wardrobe", 16), "rumpled_blanket": ("bed", 10),
    "open_book": ("reading_chair", 10), "marked_folders": ("shelves", 18),
    "recorder": ("rolltop", 13), "hoshi_letter": ("rolltop", 21),
    "desk_lamp": ("rolltop", 13), "open_ledger": ("rolltop", 13),
}
WALL_LIFTS = {
    "coat_rack": 8, "hall_portraits": 16, "mirror": 6, "mirror_sconce": 16,
    "drawn_curtain": 9, "archive_board": 9, "pipe": 6, "wall_hooks": 8,
}
THRESHOLDS = {
    (15, 17): "vertical", (15, 18): "vertical",
    (31, 19): "vertical", (31, 20): "vertical",
    (21, 11): "horizontal", (22, 11): "horizontal",
    (28, 11): "horizontal", (29, 11): "horizontal",
    (32, 10): "horizontal", (33, 10): "horizontal",
}
INSPECTIONS = {
    "false_exit": "Замок не поддаётся. За дверью тихо.",
    "clock": "Стрелки застыли. Маятник неподвижен.",
    "hoshi_box": "Ящик закрыт. Из-под крышки видны уголки снимков.",
    "latch": "Служебным ходом можно вернуться из спальни к часам в холле.",
    "mari_cards": "На верхней карте — портрет Мари.",
    "archive_records": "На кассете отмечены даты предыдущих встреч.",
    "archive_note": "Сложенная записка Хоши. Бумага стёрлась на сгибах.",
}
FLOOR_TONES = {
    "hall": ("#292f3e", "#30384a", "#363f52", "#202634"),
    "mari": ("#392b36", "#41313d", "#493844", "#2b232e"),
    "hoshi": ("#273739", "#2e3e41", "#344649", "#202e33"),
    "alpina": ("#303140", "#373849", "#3e4053", "#262837"),
    "service": ("#2b3639", "#323f42", "#3a474a", "#212b30"),
    "attic": ("#3b2b35", "#4e3940", "#60494b", "#2d242e"),
    "basement": ("#354249", "#3d4d51", "#516161", "#26343c"),
    "basement_cistern": ("#293e47", "#324955", "#46636a", "#202f3b"),
    "basement_stores": ("#3d383b", "#494246", "#5c5254", "#302c33"),
}
WALL_COLOURS = ("#141824", "#44485b", "#363b4c", "#272c3e", "#363852", "#2b3345")
UPPER_WALL_COLOURS = ("#191722", "#5c454e", "#483640", "#332937", "#513940", "#3c2c37")
LOWER_WALL_COLOURS = ("#12191f", "#495e61", "#37494f", "#263840", "#3d5357", "#2b4046")
HOSHI_DIALOGUE_PORTRAITS = (
    "art/hoshi/pixel-guarded/native/06-hesitate-to-speak.png",
    "art/hoshi/pixel-guarded/native/03-pendant-grip.png",
    "art/hoshi/pixel-guarded/native/05-tote-shield.png",
)


def read(path):
    return json.loads(Path(path).read_text())


def write(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n")


def build_vignette():
    width, height = 320, 180
    opacity = bytearray()
    for y in range(height):
        for x in range(width):
            radius = hypot((2 * x + 1) / width - 1, (2 * y + 1) / height - 1)
            falloff = min(1.0, max(0.0, (radius - 0.48) / 0.67))
            opacity.append(round(255 * falloff ** 2 * (3 - 2 * falloff)))
    image = Image.new("RGBA", (width, height))
    image.putalpha(Image.frombytes("L", image.size, bytes(opacity)))
    image.save(EXPLORATION / "effects" / "vignette.png", optimize=True)


def split_sheet(path):
    with Image.open(path) as source:
        sheet = source.convert("RGBA")
    width, height = sheet.size
    alpha = sheet.getchannel("A")
    alpha = alpha.point(lambda value: 255 if value >= 96 else 0)
    if alpha.getextrema() != (0, 255):
        raise ValueError(f"{path}: expected opaque sprite pixels and transparent margins")
    projection = alpha.resize((width, 1), Image.Resampling.BOX).tobytes()
    occupied = [i for i, density in enumerate(projection) if density > 3]
    split = min(range(width * 25 // 100, width * 75 // 100),
                key=lambda x: (projection[x], abs(x - width / 2)))
    gaps = [(right - left, (right + left) // 2)
            for left, right in zip(occupied, occupied[1:])
            if width * .25 < (right + left) / 2 < width * .75]
    if gaps and max(gaps)[0] > width * .025:
        split = max(gaps)[1]
    result = []
    for left, right in ((0, split), (split, width)):
        view = sheet.crop((left, 0, right, height))
        bounds = alpha.crop((left, 0, right, height)).getbbox()
        if bounds is None or min(bounds[2] - bounds[0], bounds[3] - bounds[1]) < 12:
            raise ValueError(f"{path}: both views must contain a complete silhouette")
        result.append(view.crop(bounds))
    return result


def native_sprite(view, box, flat=False):
    if flat:
        width, height = box
    else:
        draw_width, draw_height = box
        fit = min(draw_width / view.width, draw_height / view.height)
        width = max(1, round(view.width * fit))
        height = max(1, round(view.height * fit))
    rgb = view.convert("RGB").resize((width, height), Image.Resampling.LANCZOS)
    rgb = ImageEnhance.Brightness(rgb).enhance(1.19)
    alpha = view.getchannel("A").resize((width, height), Image.Resampling.LANCZOS)
    rgb.putalpha(alpha.point(lambda value: 255 if value >= 108 else 0))
    return rgb


def orient_flat(view, size):
    if (view.width >= view.height) != (size[0] >= size[1]):
        return view.transpose(Image.Transpose.ROTATE_90)
    return view


def prepare_views(design, sources):
    views = {}
    details = {}
    for item in design:
        key = item["id"]
        front, side = split_sheet(sources[key]["path"])
        if item["layer"] == "floor":
            size = round(item["w"] * TILE), round(item["h"] * TILE)
            front = orient_flat(front, size)
            side = orient_flat(side, size[::-1])
        detail_front = native_sprite(front, (116, 100))
        detail_right = native_sprite(side, (116, 100))
        details[key] = {"front": detail_front, "right": detail_right, "left": ImageOps.mirror(detail_right)}
        width, height = item["drawWidth"], item["drawHeight"]
        if item["layer"] == "floor":
            front = native_sprite(front, size, flat=True)
            side = native_sprite(side, size[::-1], flat=True)
        else:
            front = native_sprite(front, (width, height))
            side = native_sprite(side, (max(width, height), front.height))
        views[key] = {"front": front, "right": side, "left": ImageOps.mirror(side)}
    return views, details


def build_palette(views):
    samples = [pixel[:3] for angles in views.values() for name in ("front", "right")
               for pixel in angles[name].getdata() if pixel[3]]
    palette_source = Image.new("RGB", (len(samples), 1))
    palette_source.putdata(samples)
    palette = palette_source.quantize(colors=96, dither=Image.Dither.NONE)
    values = palette.getpalette()[:96 * 3]
    colours = {tuple(values[i:i + 3]) for i in range(0, len(values), 3)}
    target = Image.new("P", (1, 1))
    target.putpalette(values + values[-3:] * (256 - len(values) // 3))
    return target, colours


def pack_views(views, palette=None):
    x = y = row_height = 0
    packed = {}
    sprites = []
    for item, angles in views.items():
        packed[item] = {}
        for direction in VIEWS:
            source = angles[direction]
            image = source
            if palette is not None:
                image = source.convert("RGB").quantize(palette=palette, dither=Image.Dither.NONE).convert("RGBA")
                image.putalpha(source.getchannel("A"))
            if x + image.width + 2 > ATLAS_WIDTH:
                x = 0
                y += row_height + 2
                row_height = 0
            packed[item][direction] = [x, y, image.width, image.height]
            sprites.append((image, (x, y)))
            x += image.width + 2
            row_height = max(row_height, image.height)
    height = ((y + row_height + TILE - 1) // TILE) * TILE
    atlas = Image.new("RGBA", (ATLAS_WIDTH, height))
    for image, position in sprites:
        atlas.paste(image, position)
    return atlas, packed


def save_tileset(name, atlas, columns=None, count=None, **metadata):
    columns = columns or atlas.width // TILE
    atlas.save(OUTPUT / f"{name}.png", optimize=True)
    write(OUTPUT / f"{name}.tsj", {
        "type": "tileset", "name": name, "tilewidth": TILE, "tileheight": TILE,
        "columns": columns, "tilecount": count or columns * (atlas.height // TILE),
        "spacing": 0, "margin": 0, "image": f"{name}.png",
        "imagewidth": atlas.width, "imageheight": atlas.height,
        **metadata,
    })


def floor_room(x, y):
    if y >= 12 and x < 16:
        return "mari"
    if y >= 11 and x >= 32:
        return "hoshi"
    if y < 12 and x < 27:
        return "alpina"
    return "service" if y < 12 else "hall"


def floor_tile(room, x, y):
    low, medium, high, seam = FLOOR_TONES[room]
    image = Image.new("RGBA", (TILE, TILE), low)
    draw = ImageDraw.Draw(image)
    rng = random.Random(x + y * 83)
    if room.startswith("basement"):
        draw.rectangle((0, 0, 14, 14), fill=low if (x + y) % 3 else medium)
        draw.line((0, 15, 15, 15), fill=seam)
        draw.line((15, 0, 15, 15), fill=seam)
        draw.line((1, 0, 13, 0), fill=medium)
        for _ in range(7):
            draw.point((rng.randrange(1, 14), rng.randrange(1, 14)), fill=high)
        return image
    if room in ("hall", "service"):
        for dx in (0, 8):
            for dy in (0, 8):
                if (dx == dy) ^ (room == "service"):
                    draw.rectangle((dx, dy, dx + 7, dy + 7), fill=medium)
                draw.line((dx, dy + 7, dx + 7, dy + 7), fill=seam)
                draw.point((dx + 1, dy + 1), fill=high)
        return image
    for row in range(0, TILE, 4):
        draw.line((0, row, 15, row), fill=seam)
        join = (x * 3 + y * 7 + row * 5) % 17
        if join < TILE:
            draw.line((join, row, join, row + 3), fill=seam)
        start = rng.randrange(0, 11)
        draw.line((start, row + 1, start + rng.randrange(1, 5), row + 1), fill=medium)
        draw.point((rng.randrange(TILE), row + 2), fill=high)
    return image


def wall_tile(direction, colours):
    cap, rim, band, lower, inset, edge = colours
    image = Image.new("RGBA", (TILE, TILE), cap)
    draw = ImageDraw.Draw(image)
    if direction == "north":
        draw.rectangle((0, 2, 15, 13), fill=band)
        for x in (4, 12):
            draw.line((x, 4, x, 11), fill=inset)
        draw.line((0, 2, 15, 2), fill=rim)
        draw.line((0, 12, 15, 12), fill=edge)
        draw.rectangle((0, 14, 15, 15), fill=lower)
    elif direction == "south":
        draw.line((0, 0, 15, 0), fill=rim)
        draw.rectangle((0, 1, 15, 5), fill=band)
        draw.line((0, 5, 15, 5), fill=lower)
    elif direction in ("west", "east"):
        if direction == "west":
            draw.rectangle((10, 0, 15, 15), fill=band)
            draw.line((10, 0, 10, 15), fill=rim)
        else:
            draw.rectangle((0, 0, 5, 15), fill=band)
            draw.line((5, 0, 5, 15), fill=rim)
    return image


def draw_threshold(image, direction):
    draw = ImageDraw.Draw(image)
    if direction == "vertical":
        draw.rectangle((5, 0, 10, 15), fill="#514955")
        draw.line((5, 0, 5, 15), fill="#635867")
        draw.line((10, 0, 10, 15), fill="#2c2935")
    else:
        draw.rectangle((0, 5, 15, 10), fill="#514955")
        draw.line((0, 5, 15, 5), fill="#635867")
        draw.line((0, 10, 15, 10), fill="#2c2935")


def terrain(map_data, layers, area=None, wall_colours=WALL_COLOURS):
    width, height = map_data["width"], map_data["height"]
    original_floor = layers["floor"]["data"]
    floor = {(i % width, i // width) for i, tile in enumerate(original_floor) if tile}
    tile_images = []
    distinct = {}

    def gid(image):
        key = image.tobytes()
        if key not in distinct:
            tile_images.append(image)
            distinct[key] = len(tile_images)
        return distinct[key]

    for y in range(height):
        for x in range(width):
            p = (x, y)
            i = y * width + x
            if p in floor:
                image = floor_tile(area or floor_room(x, y), x, y)
                if area is None and p in THRESHOLDS:
                    draw_threshold(image, THRESHOLDS[p])
                layers["floor"]["data"][i] = gid(image)
            elif layers["walls"]["data"][i]:
                direction = next((name for step, name in (
                    ((0, 1), "north"), ((0, -1), "south"),
                    ((1, 0), "west"), ((-1, 0), "east"),
                ) if (x + step[0], y + step[1]) in floor), "corner")
                layers["walls"]["data"][i] = gid(wall_tile(direction, wall_colours))
    columns = 32
    atlas = Image.new("RGBA", (columns * TILE, ((len(tile_images) + columns - 1) // columns) * TILE))
    for i, image in enumerate(tile_images):
        atlas.paste(image, ((i % columns) * TILE, (i // columns) * TILE))
    save_tileset(f"terrain_{area}" if area else "terrain", atlas, columns, len(tile_images))
    return atlas


def prop(name, value):
    data_type = {bool: "bool", int: "int", float: "float", str: "string"}[type(value)]
    return dict(name=name, type=data_type, value=value)


def object_adder(map_data, layers):
    def add(layer, name, x, y, w, h, kind="", fields=None):
        layers[layer]["objects"].append(dict(id=map_data["nextobjectid"], name=name, x=x, y=y,
            width=w, height=h, rotation=0, visible=True, type=kind, properties=fields or []))
        map_data["nextobjectid"] += 1
    return add


def add_stair(add, flight, x, y, down_to=None):
    w, h, direction, _, room, spawn, label = FLIGHTS[flight]
    if down_to:
        room, label = f"mansion_{down_to}_320", "Глубже в подвал"
    add("props_depth", label, x, y, w, h, "sprite", [
        prop("sprite", f"mansion_props/stairs_{flight}.png"), prop("depth_offset", -h)])
    rails_y = y if direction < 0 else y + 7
    for rail_x in (x, x + w - 7):
        add("collision", f"Перила · {label}", rail_x, rails_y, 7, h - 7)
    add("triggers", label, x + 7, y, w - 14, h, "stairs", [
        prop("direction", direction), prop("target_room", room), prop("target_spawn", spawn),
        prop("dungeon_descent", bool(down_to))])


def build_map(design, packed, rugs, carpet_offsets):
    map_data = read(ROOMS / "mansion_layout_draft_320.tmj")
    style = read(ROOMS / "mansion_furniture_320.tmj")
    layers = {layer["name"]: layer for layer in map_data["layers"]}
    style_layers = {layer["name"]: layer for layer in style["layers"]}
    map_data["properties"] = deepcopy(style["properties"])
    map_data["properties"] += [prop("vignette_opacity", 0.18), prop("floor_name", "Холл · первый этаж")]
    map_data["tilesets"] = [
        {"firstgid": 1, "source": "../mansion_props/terrain.tsj"},
        {"firstgid": CARPET_GID, "source": "../mansion_props/carpets.tsj"},
        {"firstgid": ATLAS_GID, "source": "../mansion_props/sprites.tsj"},
    ]
    map_data["backgroundcolor"] = "#141824"
    width, height = map_data["width"], map_data["height"]
    carpet_layer = deepcopy(layers["floor"])
    carpet_layer.update(id=map_data["nextlayerid"], name="carpets", data=[0] * (width * height))
    map_data["nextlayerid"] += 1
    map_data["layers"].insert(map_data["layers"].index(layers["floor"]) + 1, carpet_layer)
    atmosphere = {"id": map_data["nextlayerid"], "name": "atmosphere", "type": "objectgroup",
                  "draworder": "topdown", "objects": [], "opacity": 1, "visible": True, "x": 0, "y": 0}
    map_data["nextlayerid"] += 1
    map_data["layers"].append(atmosphere)
    layers["atmosphere"] = atmosphere
    for rug in rugs:
        for dx, dy, tile_id in rectangle_tile_ids(carpet_offsets[rug["id"]], rug["w"], rug["h"]):
            x, y = rug["x"] + dx, rug["y"] + dy
            if not (0 <= x < width and 0 <= y < height):
                raise ValueError(f"{rug['id']}: carpet extends outside the map")
            index = y * width + x
            if not layers["floor"]["data"][index] or carpet_layer["data"][index]:
                raise ValueError(f"{rug['id']}: carpet needs empty floor")
            carpet_layer["data"][index] = CARPET_GID + tile_id
    layers["props_back"]["data"] = [0] * (map_data["width"] * map_data["height"])
    layers["props_depth"]["objects"] = []
    layers["entities"]["objects"] = [o for o in layers["entities"]["objects"]
                                     if o["name"] != "final" and
                                     not any(p["name"] == "npc" for p in o["properties"])]
    for entity in layers["entities"]["objects"]:
        for field in entity["properties"]:
            if field["name"] == "message" and entity["name"] in INSPECTIONS:
                field["value"] = INSPECTIONS[entity["name"]]
        if entity["name"] == "clock":
            entity.update(x=396, y=225)
    layers["triggers"]["objects"] = []
    add = object_adder(map_data, layers)

    add("atmosphere", "Центральный коридор с монстрами", 256, 248, 240, 104, "vignette",
        [prop("opacity", 0.65)])

    lookup = {o["id"]: o for o in design}
    base_collisions = {
        tuple(o[key] for key in ("x", "y", "width", "height")): o
        for o in layers["collision"]["objects"] if o["name"] != "Стена или пустота"
    }
    for item in design:
        if item["layer"] == "floor":
            continue
        key = item["id"]
        if key == "stairs":
            layout = tuple(round(item[field] * TILE) for field in ("x", "y", "w", "h"))
            layers["collision"]["objects"].remove(base_collisions[layout])
            continue
        direction = "right" if key in SIDES_IN_GAME else "front"
        sx, sy, width, height = packed[key][direction]
        centre = round((item["x"] + item["w"] / 2) * TILE)
        if key == "archive_board":
            centre -= 15
        ground = round((item["y"] + item["h"]) * TILE)
        if key == "stair_lamp":
            centre, ground = 344, 239
        if key == "clock":
            ground += 20
        bottom = ground - WALL_LIFTS.get(key, 0)
        depth_offset = ground - bottom
        if key in SUPPORTS:
            parent_key, lift = SUPPORTS[key]
            parent = lookup[parent_key]
            bottom -= lift
            depth_offset = round((parent["y"] + parent["h"]) * TILE) + 1 - bottom
        sprite_x = centre - width // 2
        sprite_y = bottom - height
        if item["solid"]:
            base = tuple(round(item[field] * TILE) for field in ("x", "y", "w", "h"))
            collision = base_collisions[base]
            left = max(base[0], sprite_x)
            right = min(base[0] + base[2], sprite_x + width)
            top = max(base[1], sprite_y)
            bottom_edge = min(base[1] + base[3], bottom)
            if key == "clock":
                top, bottom_edge = ground - 16, ground
            collision.update(x=left, y=top, width=right - left, height=bottom_edge - top)
        add("props_depth", item["name"], sprite_x, sprite_y,
            width, height, "atlas_sprite", [prop("tileset_firstgid", ATLAS_GID),
                prop("source_x", sx), prop("source_y", sy), prop("source_width", width),
                prop("source_height", height), prop("depth_offset", depth_offset), prop("catalog_id", key)])

    # The front door belongs to the existing architecture kit.
    add("props_depth", "Главная дверь", 22 * TILE, 23 * TILE - 48, 32, 48, "sprite",
        [prop("sprite", "architecture_320/entry_door_16.png")])
    add_stair(add, "hall_attic", 288, 192)
    add_stair(add, "hall_basement", 420, 312)
    add("spawns", "from_attic", 312, 264, 0, 0)
    add("spawns", "from_basement", 440, 312, 0, 0)
    add("entities", "mirror", 468, 356, 8, 8, "inspect", [
        prop("interaction_distance", 24), prop("message", "В мутном стекле отражается лестница."),
    ])

    actors = {o["name"]: o for o in style_layers["entities"]["objects"]}
    hair_path = EXPLORATION / "palettes" / "mansion_alpina_hair.json"
    hair = read(EXPLORATION / "palettes" / "mana_hoshi_hair.json")
    hair["colors"].update({
        "#503850": "#18142a", "#686878": "#28213b", "#8898a0": "#382c4d",
        "#c8c8b8": "#524262", "#f8f0e0": "#806b83",
    })
    write(hair_path, hair)
    for source, name, tile in (("redhead", "Хоши", (44, 17)), ("mari", "Мари", (7, 16)),
                                ("redhead", "Альпина", (22, 4))):
        template = actors[source]
        properties = {p["name"]: deepcopy(p["value"]) for p in template["properties"]}
        properties.update(display_name=name, solid=True, interaction_distance=24)
        if name == "Хоши":
            dialogue = json.loads(properties["dialogue"])
            for line, portrait in zip(dialogue, HOSHI_DIALOGUE_PORTRAITS, strict=True):
                line["portrait"] = portrait
            properties["dialogue"] = json.dumps(dialogue, ensure_ascii=False)
            properties["dialogue_bottom_portrait"] = True
        if name == "Альпина":
            properties.pop("dialogue", None)
            properties["message"] = "Альпина: «Я записывала каждую попытку»."
            layers_ratio = json.loads(properties["mana_layers"])
            for component in layers_ratio:
                if component["palette"].endswith("mana_hoshi_hair.json"):
                    component["palette"] = f"palettes/{hair_path.name}"
                if component["palette"].endswith("mana_hoshi_shirt.json"):
                    component["palette"] = "palettes/mana_max_shirt.json"
            properties["mana_layers"] = json.dumps(layers_ratio)
        x, y = ((v * TILE + 8) for v in tile)
        add("entities", "npc_" + ("alpina" if name == "Альпина" else source),
            x - template["width"] / 2, y - template["height"] - properties.get("foot_offset", 0),
            template["width"], template["height"], "character",
            [prop(key, value) for key, value in properties.items()])

    for name, pos, colour, radius, intensity in (
        ("Часы", (400, 226), "#cfa66a", 48, 1.4),
        ("Лампа у лестницы на чердак", (342, 235), "#e0ad79", 37, 1.25),
        ("Лестница в подвал", (440, 331), "#82a3aa", 31, 1.1),
        ("Карточный стол", (110, 272), "#d69b76", 54, 1.5),
        ("Прикроватный свет", (704, 241), "#7b98b7", 55, 1.5),
        ("Свет у ящика", (633, 200), "#7b98b7", 38, 1.15),
        ("Письменный стол", (334, 85), "#93b391", 49, 1.6),
        ("Поворот служебного хода", (479, 151), "#839b92", 26, 1.0),
    ):
        add("lights", name, *pos, 0, 0, "light", [
            prop("color", colour), prop("radius", radius), prop("intensity", intensity), prop("enabled", True)])
    environment = terrain(map_data, layers)
    install_hoshi_repairs(map_data)
    add_patrols(map_data)
    write(ROOMS / "mansion_props_320.tmj", map_data)
    build_hoshi_kitchen()
    return [environment, *build_stair_floors(map_data, packed)]


def build_stair_floors(main_map, packed):
    atlases = []
    for area, name, opacity, wall_colours, down_to, exit_col in (
        ("attic", "Чердак", 0.20, UPPER_WALL_COLOURS, None, 0),
        ("basement", "Котельная", 0.31, LOWER_WALL_COLOURS, "basement_cistern", 9),
        ("basement_cistern", "Цистерна", 0.36, LOWER_WALL_COLOURS, "basement_stores", 12),
        ("basement_stores", "Кладовые", 0.34, WALL_COLOURS, "basement", 6),
    ):
        attic = area == "attic"
        width, height = 18, 11 if attic else 17
        room_rows = range(1, 7) if attic else range(4, 13)
        stair_rows = range(7, 10) if attic else range(1, 4)
        stair_columns = range(7, 10) if attic else range(8, 11)
        floor = {(x, y) for y in room_rows for x in range(2, 16)} | {
            (x, y) for y in stair_rows for x in stair_columns}
        if attic:
            floor -= {(2, 1), (15, 1)}
        else:
            floor |= {(x, y) for y in range(13, 16) for x in range(exit_col - 1, exit_col + 2)}
            if area == "basement_cistern":
                floor |= {(16, y) for y in range(7, 11)}
                floor -= {(2, y) for y in range(4, 8)}
            elif area == "basement_stores":
                floor |= {(1, y) for y in range(8, 12)}
                floor -= {(15, y) for y in range(10, 13)}
        map_data = {key: deepcopy(main_map[key]) for key in (
            "type", "version", "tiledversion", "orientation", "renderorder", "tilewidth", "tileheight", "infinite",
        )}
        map_data.update(width=width, height=height, nextobjectid=1, backgroundcolor=wall_colours[0],
            properties=[deepcopy(p) for p in main_map["properties"] if p["name"].startswith("player_")] +
                       [prop("floor_name", name), prop("vignette_opacity", opacity), prop("dungeon", not attic)],
            tilesets=[{"firstgid": 1, "source": f"../mansion_props/terrain_{area}.tsj"},
                      {"firstgid": ATLAS_GID, "source": "../mansion_props/sprites.tsj"}])
        layers = {}
        for layer in main_map["layers"]:
            if layer["name"] in ("carpets", "atmosphere"):
                continue
            copied = {key: value for key, value in layer.items() if key not in ("objects", "data")}
            if copied["type"] == "tilelayer":
                copied.update(width=width, height=height, data=[0] * (width * height))
            else:
                copied["objects"] = []
            layers[copied["name"]] = copied
        map_data["layers"] = list(layers.values())
        map_data["nextlayerid"] = max(layer["id"] for layer in layers.values()) + 1
        add = object_adder(map_data, layers)
        for y in range(height):
            for x in range(width):
                index = y * width + x
                if (x, y) in floor:
                    layers["floor"]["data"][index] = 1
                else:
                    add("collision", "Стена или пустота", x * TILE, y * TILE, TILE, TILE)
                    if any((x + dx, y + dy) in floor for dx, dy in ((0, 1), (0, -1), (1, 0), (-1, 0))):
                        layers["walls"]["data"][index] = 1

        if attic:
            spawn = (136, 104)
            add_stair(add, "attic_hall", 112, 104)
            sprite, sprite_name, sprite_bounds = "attic_window", "Круглое окно", (119, 3, 34, 30)
            props = (("waiting_bench", "Скамья у ската", 55, 74),
                     ("half_closed_case", "Уложенный чемодан", 86, 47),
                     ("half_closed_case", "Старый чемодан", 224, 52),
                     ("shadow-screen", "Ширма под чехлом", 228, 90),
                     ("film_box", "Коробка с плёнкой", 179, 54))
            inspect = ("Круглое окно", 129, 32, "На стекле остался след ладони. С чердака видны крыши за оградой.")
            lights = ((136, 28, "#9baed4", 75, 2.4), (222, 79, "#bd8e71", 39, 1.25),
                      (136, 113, "#c39773", 38, 1.45))
        else:
            spawn = (152, 72)
            add_stair(add, "basement_hall", 128, 16)
            add_stair(add, "hall_basement", exit_col * TILE + 8 - 20, 200, down_to=down_to)
            sprite, sprite_name, sprite_bounds = "basement_boiler", "Старый котёл", (65, 64, 42, 44)
            if area == "basement":
                add("collision", "Основание котла", 72, 101, 31, 7)
                props = (("pipe", "Горизонтальная труба", 60, 75),
                         ("half_closed_case", "Ящик с инструментами", 60, 144),
                         ("display_cabinet", "Шкаф с запчастями", 219, 94),
                         ("film_box", "Коробка с вентилями", 219, 132))
                inspect = ("Старый котёл", 85, 109, "Котёл холодный. В трубе за стеной всё ещё что-то стучит.")
                mood = (91, 105, "#ce9c73", 65, 2.15)
                variants = ("crawler", "two_headed", "horned_beast", "crawler")
            elif area == "basement_cistern":
                sprite, sprite_name, sprite_bounds = "basement_cistern", "Резервуар", (158, 123, 48, 30)
                add("collision", "Основание резервуара", 162, 143, 40, 10)
                props = (("pipe", "Труба над резервуаром", 213, 80),
                         ("film_box", "Коробка с прокладками", 242, 165),
                         ("waiting_bench", "Скамья у стены", 68, 173))
                inspect = ("Резервуар", 172, 154, "По поверхности воды идут круги. Под полом слышен плеск.")
                mood = (182, 146, "#73a4b9", 70, 2.1)
                variants = ("two_headed", "crawler", "crawler", "horned_beast")
            else:
                sprite_name, sprite_bounds = "Сломанный насос", (200, 74, 42, 44)
                add("collision", "Основание насоса", 207, 111, 32, 7)
                props = (("card_index", "Ларь у входа", 63, 101),
                         ("display_cabinet", "Шкаф с припасами", 224, 142),
                         ("half_closed_case", "Сундук в углу", 55, 162),
                         ("film_box", "Пустой ящик", 208, 190))
                inspect = ("Сломанный насос", 214, 120, "Рукоять заклинило. На корпусе осталось несколько глубоких царапин.")
                mood = (58, 112, "#c28d74", 61, 2.2)
                variants = ("horned_beast", "crawler", "two_headed", "crawler")
            lights = (mood, (152, 70, "#91aeb2", 43, 1.7), (150, 174, "#aaa19b", 68, 1.5),
                      (exit_col * TILE + 8, 218, "#ad937a", 50, 1.8))

        add("props_depth", sprite_name, *sprite_bounds, "sprite", [prop("sprite", f"mansion_props/{sprite}.png")])
        for item, label, centre, ground in props:
            sx, sy, w, h = packed[item]["right" if item in SIDES_IN_GAME else "front"]
            left = centre - w // 2
            add("props_depth", label, left, ground - h, w, h, "atlas_sprite", [
                prop("tileset_firstgid", ATLAS_GID), prop("source_x", sx), prop("source_y", sy),
                prop("source_width", w), prop("source_height", h)])
            if item not in ("pipe", "wall_hooks"):
                add("collision", f"Основание · {label}", left + 2, ground - 6, w - 4, 6)
        label, x, y, message = inspect
        add("entities", label, x, y, 14, 6, "inspect", [prop("interaction_distance", 24), prop("message", message)])
        for index, (x, y, colour, radius, intensity) in enumerate(lights, 1):
            add("lights", f"Свет {index}", x, y, 0, 0, "light", [
                prop("color", colour), prop("radius", radius), prop("intensity", intensity)])
        for spawn_name in ("start", "from_hall"):
            add("spawns", spawn_name, *spawn, 0, 0)
        if not attic:
            lanes = ((114, 191, 116), (112, 208, 160), (87, 186, 190), (80, 135, 132))
            strengths = {"crawler": (25., 2), "two_headed": (20., 3), "horned_beast": (16., 4)}
            add_patrols(map_data, [
                (sprite, *lane, strengths[sprite][0], 0.55 + slot * 1.8, strengths[sprite][1], slot)
                for slot, (sprite, lane) in enumerate(zip(variants, lanes, strict=True))
            ])
        atlases.append(terrain(map_data, layers, area, wall_colours))
        write(ROOMS / f"mansion_{area}_320.tmj", map_data)
    return atlases


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sources", type=Path, required=True, help="ImageGen result paths and prompts by object id")
    args = parser.parse_args()
    design = read(OUTPUT / "design.json")
    sources = read(args.sources)
    missing = [o["id"] for o in design if not sources.get(o["id"], {}).get("path")]
    if missing:
        parser.error("missing turnaround sheets: " + ", ".join(missing))
    for source in sources.values():
        source["path"] = args.sources.resolve().parent / source["path"]
    views, details = prepare_views(design, sources)
    palette, colours = build_palette(views)
    atlas, packed = pack_views(views, palette)
    detail_atlas, detail_rects = pack_views(details)
    detail_atlas.save(OUTPUT / "review-detail.png", optimize=True)
    save_tileset("sprites", atlas)
    rugs = [item for item in design if item["layer"] == "floor"]
    carpet_atlas, carpet_metadata, carpet_offsets = build_carpet_tileset(rugs, atlas, packed)
    save_tileset("carpets", carpet_atlas, **carpet_metadata)
    stair_art = save_stair_art(OUTPUT)
    terrain_atlases = build_map(design, packed, rugs, carpet_offsets)
    build_vignette()
    for image in (carpet_atlas, *terrain_atlases, *stair_art):
        colours.update(pixel[:3] for pixel in image.getdata() if pixel[3])
    for path in (EXPLORATION / "monsters").glob("*_corridor.png"):
        with Image.open(path) as atlas:
            colours.update(pixel[:3] for pixel in atlas.getdata() if pixel[3])
    output_palette = ["GIMP Palette", "Name: Mansion candidate art", "Columns: 8"]
    output_palette += ["{:3} {:3} {:3}".format(*colour) for colour in sorted(colours)]
    (EXPLORATION / "palettes" / "mansion_props.gpl").write_text("\n".join(output_palette) + "\n")
    catalog = {
        "rooms": ROOM_NAMES, "atlas": "sprites.png", "detailAtlas": "review-detail.png", "objects": [
            {"id": o["id"], "name": o["name"], "room": o["room"], "views": packed[o["id"]],
             "details": detail_rects[o["id"]]}
            for o in design
        ],
    }
    (OUTPUT / "catalog.js").write_text("window.mansionCatalog = " + json.dumps(catalog, ensure_ascii=False) + ";\n")
    write(OUTPUT / "prompts.json", {o["id"]: {"name": o["name"], "prompt": sources[o["id"]]["prompt"]}
                                    for o in design})
    print(f"Built {len(design)} objects, {len(design) * len(VIEWS)} views and a 48×24 map.")


if __name__ == "__main__":
    main()
