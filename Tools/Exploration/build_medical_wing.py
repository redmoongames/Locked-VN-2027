#!/usr/bin/env python3
"""Build the medical wing art packs and a layout study of the current level."""

import json
from collections import deque
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

from PIL import Image, ImageDraw, ImageFont

from mari_wing_art import TILE
from medical_wing_art import PROPS

ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / "Assets"
EXPLORATION = ASSETS / "Mansion"
OUTPUT = ROOT / "Output" / "Medical-Wing"
SOURCE = EXPLORATION / "Maps" / "mansion_courtyard_320.tmj"
ABSTRACT_PLAN = Path(__file__).with_name("sources") / "courtyard" / "abstract-plan.json"
SCALE = 2
PAPER = "#171f24"
TYPE = "#dbe6de"
MUTED = "#a3b6b1"
INK_FOR_ROUTE = "#132327"


def font(size, bold=False):
    return ImageFont.truetype(ASSETS / "Fonts" / f"Montserrat-{'Black' if bold else 'Regular'}.ttf", size)


def read(path):
    return json.loads(path.read_text(encoding="utf-8"))


def write(path, value):
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def properties(obj):
    return {entry["name"]: entry["value"] for entry in obj.get("properties", ())}


def footprint_cells(x, y, width, depth):
    return {(col, row) for col in range(x, x + width) for row in range(y, y + depth)}


def build_packs():
    catalog = {"objects": {}, "floor_objects": {}, "wall_objects": {}}
    grouped = {"floor": {}, "wall": {}}
    for prop in PROPS:
        size = (prop.width, prop.depth)
        surface = "wall" if prop.category == "wall_objects" else "floor"
        grouped[surface].setdefault(size, []).append(prop)
        path = f"Props/Sprites/{prop.category}/{prop.id}/{prop.facing}.png"
        target = OUTPUT / path
        target.parent.mkdir(parents=True, exist_ok=True)
        art = prop.sprite()
        expected = (prop.width*TILE, prop.depth*TILE + prop.rise)
        if art.size != expected or art.getchannel("A").getextrema() != (0, 255):
            raise ValueError(f"{prop.id}: expected transparent RGBA PNG of size {expected}")
        art.save(target, optimize=True)
        catalog[prop.category][prop.id] = {
            "name": prop.name,
            "solid": prop.category == "objects",
            "views": {prop.facing: {"sprite": path, "size": list(art.size), "footprint": list(size)}},
        }

    write(OUTPUT / "catalog.json", catalog)
    for surface, groups in grouped.items():
        sheet = sprite_sheet(surface, groups)
        categories = ("wall_objects",) if surface == "wall" else ("objects", "floor_objects")
        subset = {category: catalog[category] for category in categories}
        with ZipFile(OUTPUT / f"medical-wing-{surface}.zip", "w", ZIP_DEFLATED) as archive:
            archive.writestr("catalog.json", json.dumps(subset, ensure_ascii=False, indent=2) + "\n")
            archive.write(OUTPUT / "SPRITES.md", "README.md")
            archive.write(sheet, sheet.name)
            for category in subset.values():
                for entry in category.values():
                    for view in entry["views"].values():
                        path = view["sprite"]
                        archive.write(OUTPUT / path, path)


def sprite_sheet(surface, groups):
    wall = surface == "wall"
    width, header = 1100, 124
    scale = 4 if wall else 3
    rows = [(size, [(prop, prop.sprite()) for prop in props]) for size, props in groups.items()]
    heights = [max(art.height for _, art in row)*scale + 72 for _, row in rows]
    paper = Image.new("RGB", (width, header + sum(heights) + 22), PAPER)
    d = ImageDraw.Draw(paper)
    d.text((34, 24), "Медблок / настенные объекты" if wall else "Медблок / напольные объекты", font=font(33, True), fill=TYPE)
    d.text((36, 76), "Тайл 16 × 16 px  •  ширина × высота" if wall else
           "Тайл 16 × 16 px  •  ширина × глубина", font=font(18), fill=MUTED)
    y = header
    for (size, props), row_height in zip(rows, heights):
        d.line((34, y, width-34, y), fill="#344b4d")
        d.text((36, y+28), f"{size[0]} × {size[1]}", font=font(25, True), fill="#b9ddcd")
        for column, (prop, art) in enumerate(props):
            center = 286 + column*294
            right = center + 129
            d.rectangle((center-129, y+12, right, y+row_height-39), fill="#26353b" if wall else "#263338")
            art = art.resize((art.width*scale, art.height*scale), Image.Resampling.NEAREST)
            left = center-art.width//2
            bottom = y+row_height-47
            footprint_top = bottom-prop.depth*TILE*scale
            d.rectangle((left, footprint_top, left+art.width-1, bottom-1),
                        fill="#3c5458" if wall else "#3d534e", outline="#648078")
            for x in range(left+TILE*scale, left+art.width, TILE*scale):
                d.line((x, footprint_top+1, x, bottom-2), fill="#506968")
            for top in range(footprint_top+TILE*scale, bottom, TILE*scale):
                d.line((left+1, top, left+art.width-2, top), fill="#506968")
            paper.paste(art, (left, bottom-art.height), art)
            d.text((center, y+row_height-28), prop.name, font=font(16), fill=TYPE, anchor="mt")
        y += row_height
    path = OUTPUT / f"{surface}-sprites.png"
    paper.save(path, optimize=True)
    return path


def tile_graphics(map_data, gids):
    graphics = {}
    for entry in map_data["tilesets"]:
        first = entry["firstgid"]
        path = (SOURCE.parent / entry["source"]).resolve()
        ts = read(path)
        indices = sorted(gid-first for gid in gids if first <= gid < first+ts["tilecount"])
        if not indices:
            continue
        with Image.open(path.parent / ts["image"]) as sheet:
            sheet = sheet.convert("RGBA")
            tw, th = ts["tilewidth"], ts["tileheight"]
            gap, margin = ts.get("spacing", 0), ts.get("margin", 0)
            for i in indices:
                x = margin + (i % ts["columns"])*(tw+gap)
                y = margin + (i // ts["columns"])*(th+gap)
                graphics[first+i] = sheet.crop((x, y, x+tw, y+th))
    return graphics


def trace(points, walkable):
    path = [points[0]]
    for start, end in zip(points, points[1:]):
        if start not in walkable or end not in walkable:
            raise ValueError(f"Route touches an obstructed waypoint: {start} → {end}")
        parents = {start: None}
        queue = deque([start])
        while queue and end not in parents:
            x, y = queue.popleft()
            for neighbor in ((x+1, y), (x, y-1), (x-1, y), (x, y+1)):
                if neighbor in walkable and neighbor not in parents:
                    parents[neighbor] = (x, y)
                    queue.append(neighbor)
        if end not in parents:
            raise ValueError(f"Route is disconnected: {start} → {end}")
        leg = []
        current = end
        while current != start:
            leg.append(current)
            current = parents[current]
        path.extend(reversed(leg))
    return path


def load_sprite(path, width, height, render):
    with Image.open(path) as source:
        sprite = source.convert("RGBA").crop((0, 0, width, height))
    return sprite, render


def build_layout():
    plan = read(OUTPUT / "layout.json")
    map_data = read(SOURCE)
    original = read(ABSTRACT_PLAN)["floors"][0]
    pad = (map_data["width"] - original["width"]) // 2
    x0, y0, wide, high = plan["preview_bounds"]
    scope = footprint_cells(x0, y0, wide, high)
    layers = {layer["name"]: layer for layer in map_data["layers"]}
    walls = layers["walls"]["data"]
    floor = layers["floor"]["data"]

    def index(point):
        x, y = point
        return (y+pad)*map_data["width"] + x+pad

    def pixels(point):
        return tuple(v*TILE for v in point)

    p0x, p0y = pixels((x0+pad, y0+pad))
    tw, th = pixels((wide, high))
    canvas = Image.new("RGBA", (tw, th), "#192228")
    order = ("floor", "carpets", "walls", "props_back", "props_front")
    tile_ids = {layers[layer]["data"][index(p)] & 0x0FFFFFFF for layer in order for p in scope}
    images = tile_graphics(map_data, tile_ids - {0})
    for layer in order:
        for x, y in scope:
            gid = layers[layer]["data"][index((x, y))]
            if gid:
                art = images[gid & 0x0FFFFFFF]
                if gid & 0x20000000:
                    art = art.transpose(Image.Transpose.TRANSPOSE)
                if gid & 0x80000000:
                    art = art.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
                if gid & 0x40000000:
                    art = art.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
                canvas.alpha_composite(art, pixels((x-x0, y-y0)))

    def nearby(o):
        return (o["x"] < p0x+tw and o["x"]+o["width"] >= p0x
                and o["y"] < p0y+th and o["y"]+o["height"] >= p0y)

    walk = {point for point in scope if floor[index(point)] and not walls[index(point)]}
    blocked = set()
    for obj in layers["collision"]["objects"]:
        if obj["type"] == "wall" or not nearby(obj):
            continue
        ox, oy, ow, oh = (obj[k] for k in ("x", "y", "width", "height"))
        if properties(obj).get("door_id"):
            continue
        for x, y in walk:
            cx, cy = pixels((x+pad+.5, y+pad+.5))
            if ox <= cx < ox+ow and oy <= cy < oy+oh:
                blocked.add((x, y))

    placed = []
    hatch, = (obj for obj in layers["props_depth"]["objects"]
              if properties(obj).get("sprite") == plan["hatch_sprite"])
    hatch_cell = (hatch["x"] / TILE - pad, hatch["y"] / TILE - pad)
    for obj in layers["props_depth"]["objects"]:
        p = properties(obj)
        if not nearby(obj) or not p.get("sprite"):
            continue
        if p.get("ring_condition") or "roof" in p["sprite"]:
            continue
        x, y, w, h = (round(obj[k]) for k in ("x", "y", "width", "height"))
        depth = -1 if p.get("mount") == "wall" or "wall_object_id" in p else y-p0y+h
        depth += p.get("depth_offset", 0)
        placed.append(load_sprite(EXPLORATION / p["sprite"], w, h, (depth, x-p0x, y-p0y)))
    for obj in layers["entities"]["objects"]:
        prop = properties(obj)
        if obj["type"] == "door" and nearby(obj) and prop.get("sprite_open"):
            x, y, w, h = (round(obj[k]) for k in ("x", "y", "width", "height"))
            placed.append(load_sprite(EXPLORATION / prop["sprite_open"], w, h, (-1, x-p0x, y-p0y)))
    for sprite, (_, left, top) in sorted(placed, key=lambda entry: entry[1]):
        canvas.alpha_composite(sprite, (left, top))

    decorate_and_save(canvas, plan, walk - blocked, hatch_cell)


def decorate_and_save(canvas, plan, walkable, hatch_cell):
    x0, y0, _, _ = plan["preview_bounds"]
    width, height = canvas.width*SCALE, canvas.height*SCALE
    margin, header, footer = 32, 117, 93

    def make_board():
        board = Image.new("RGB", (width+2*margin, height+header+footer), PAPER)
        d = ImageDraw.Draw(board)
        d.text((margin, 23), "Медблок / схема расстановки", font=font(33, True), fill=TYPE)
        d.text((margin, 70), "Жилой этаж · север сверху · основа из текущей карты", font=font(19), fill=MUTED)
        board.paste(canvas.resize((width, height), Image.Resampling.NEAREST), (margin, header))
        return board, d

    def screen(point):
        x, y = point
        return (round((x-x0)*TILE*SCALE+margin), round((y-y0)*TILE*SCALE+header))

    def badge(d, at, label):
        x, y = screen(at)
        selected = font(17, True)
        length = d.textlength(label, font=selected)
        d.rounded_rectangle((x, y, x+length+18, y+27), radius=4, fill="#19282d", outline="#5b7772")
        d.text((x+9, y+3), label, font=selected, fill=TYPE)

    hatch_x, hatch_y = hatch_cell
    labels = (((62.3, y0+.1), "Библиотека"), ((75, 41.1), "Предоперационная"),
              ((67.5, 47.15), "Операционная"), ((91, 47.05), "Медицинский центр"),
              ((hatch_x-.1, hatch_y+3.1), "Служебное помещение"))
    board, d = make_board()
    for location, label in labels:
        badge(d, location, label)
    d.text((margin, height+header+28), "В медцентре стойка и две койки. Спуск в подвал находится в отдельном служебном помещении.",
           font=font(16), fill=MUTED)
    board.save(OUTPUT / "layout.png", optimize=True)

    board, d = make_board()
    for i, route in enumerate(plan["routes"]):
        cells = trace([tuple(point) for point in route["waypoints"]], walkable)
        offset = .1 if i else -.1
        coords = [screen((x+.5+offset, y+.5+offset)) for x, y in cells]
        color = route["color"]
        d.line(coords, fill="#1b2b30", width=7, joint="curve")
        d.line(coords, fill=color, width=3, joint="curve")
        for x, y in (coords[0], coords[-1]):
            d.ellipse((x-5, y-5, x+5, y+5), fill=color, outline=INK_FOR_ROUTE)
        top = height+header+21+i*29
        d.line((margin, top+10, margin+22, top+10), fill=color, width=4)
        d.text((margin+35, top), route["name"], font=font(17), fill=TYPE)
    for location, label in labels:
        badge(d, location, label)
    board.save(OUTPUT / "layout-routes.png", optimize=True)


if __name__ == "__main__":
    build_packs()
    build_layout()
