#!/usr/bin/env python3
"""Build the two-floor atrium on the imported mansion plan (Map 16)."""

import argparse
from bisect import bisect_right
from dataclasses import dataclass
from functools import cache
import json
from math import cos, pi, sin, sqrt
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageEnhance
import map_editing


EXPLORATION = Path(__file__).resolve().parents[2] / "Assets/Mansion"
PACK = Path("Architecture/hall_atrium")
GROUND = "mansion_courtyard_320.tmj"
UPPER = "mansion_courtyard_attic_320.tmj"
TILE = 16
OPEN_LEFT, OPEN_TOP, OPEN_RIGHT, RAIL_FOOT = 896, 832, 1104, 1167
DROP = 40
PIERS = (808, 936, 1030, 1080)
ARCADES = (984, 1143)
CHANDELIERS = ((984, 1040), (984, 1104))
PIER_HEIGHT = 3 * TILE
ARCH_HEIGHT = 2 * TILE
PIER_FOOT_DEPTH = 5

STONE_DARK = "#29232e"
STONE_SIDE = "#3e323b"
STONE = "#665459"
STONE_LIGHT = "#937b72"
STONE_TOP = "#aa937e"
GROUT = "#4e4048"
METAL_DARK = "#37252b"
BRONZE = "#866044"
BRASS = "#c39767"
WAX = "#d8c7ae"


def load(path):
    return json.loads(path.read_bytes())


def properties(obj):
    return {entry["name"]: entry["value"] for entry in obj.get("properties", [])}


def layers(data):
    return {layer["name"]: layer for layer in data["layers"]}


def rectangle(draw, x, y, width, height, color):
    draw.rectangle((x, y, x + width - 1, y + height - 1), fill=color)


@dataclass(frozen=True)
class Art:
    key: str
    x: int
    y: int
    image: Image.Image

    @property
    def bounds(self):
        return self.x, self.y, self.image.width, self.image.height


def pier(x, foot, above=False):
    art = Image.new("RGBA", (20, PIER_HEIGHT))
    draw = ImageDraw.Draw(art)
    front = STONE if not above else STONE_SIDE
    # One tile of capital above two tiles of shaft and plinth.
    rectangle(draw, 4, TILE, 12, 2*TILE, STONE_DARK)
    rectangle(draw, 5, TILE, 9, 2*TILE, front)
    rectangle(draw, 5, TILE, 1, 2*TILE, STONE_LIGHT)
    for y in range(TILE+8, PIER_HEIGHT-6, 8):
        rectangle(draw, 5, y, 11, 1, GROUT)
        rectangle(draw, 6, y + 1, 7, 1, STONE if above else STONE_LIGHT)
    rectangle(draw, 2, PIER_HEIGHT-5, 16, 5, STONE_DARK)
    rectangle(draw, 2, PIER_HEIGHT-5, 12, 3, front)
    rectangle(draw, 2, PIER_HEIGHT-5, 15, 1, STONE_LIGHT)
    rectangle(draw, 3, 4, 15, 8, STONE_DARK)
    rectangle(draw, 4, 4, 11, 7, front)
    rectangle(draw, 2, 0, 16, 4, STONE_DARK)
    rectangle(draw, 2, 0, 13, 2, STONE_LIGHT)
    rectangle(draw, 2, 11, 16, 5, STONE_DARK)
    rectangle(draw, 2, 11, 12, 2, STONE_LIGHT)
    rectangle(draw, 3, 13, 11, 2, front)
    if above:
        draw.polygon(((2,3), (6,0), (19,0), (16,3)), fill=STONE_TOP)
        draw.polygon(((2,11), (4,9), (17,9), (16,11)), fill=STONE_LIGHT)
    return Art("pier", x-10, foot+PIER_FOOT_DEPTH-PIER_HEIGHT, art)


def arch(left, right, foot):
    span = right - left
    art = Image.new("RGBA", (span+12, ARCH_HEIGHT))
    draw = ImageDraw.Draw(art)
    spring, rise, top = ARCH_HEIGHT-7, 19, 5
    curve = [round(spring-rise*sqrt(max(0, 1-(2*i/span-1)**2))) for i in range(span+1)]
    for i, y in enumerate(curve):
        x = i + 5
        draw.line((x+3, y-top, x+3, y+5), fill=STONE_TOP)
        draw.line((x, y+1, x, y+6), fill=STONE_DARK)
        draw.line((x, y, x, y+4), fill=STONE_SIDE)
        draw.point((x, y), fill=STONE_LIGHT)
        draw.point((x, y+5), fill=GROUT)
    for i in range(7, span, 8):
        y = curve[i]
        draw.line((i+8, y-top, i+5, y+3), fill=GROUT)
    middle = span//2 + 5
    top_y = curve[span//2]
    draw.polygon(((middle-4, top_y-2), (middle+4, top_y-2), (middle+2, top_y+7),
                  (middle-2, top_y+7)), fill=STONE)
    draw.polygon(((middle-4, top_y-2), (middle, top_y-6), (middle+8, top_y-6),
                  (middle+4, top_y-2)), fill=STONE_TOP)
    draw.line((middle-3, top_y-1, middle+3, top_y-1), fill=STONE_LIGHT)
    return Art("arch", left-5, foot+PIER_FOOT_DEPTH-PIER_HEIGHT-ARCH_HEIGHT, art)


def chandelier(x, foot):
    art = Image.new("RGBA", (51, 42))
    draw = ImageDraw.Draw(art)
    center = (24, 28)
    radius_x, radius_y = 20, 11
    cx, cy = center
    ovals = [(cx-radius_x, cy-radius_y, cx+radius_x, cy+radius_y),
             (cx-radius_x, cy-radius_y+3, cx+radius_x, cy+radius_y+2)]
    draw.ellipse(ovals[1], outline=METAL_DARK, width=3)
    candles = [(round(cx+radius_x*cos(step*pi/4)), round(cy+radius_y*sin(step*pi/4)))
               for step in range(8)]
    for px, py in candles:
        draw.line((cx, cy, px, py), fill=BRONZE, width=2)
        draw.line((cx+1, cy-1, px, py-1), fill=BRASS)
    draw.ellipse(ovals[0], outline=BRASS, width=2)
    draw.arc(ovals[0], 180, 335, fill=BRONZE)
    draw.line((cx, 0, cx, cy+2), fill=METAL_DARK, width=3)
    for y in range(1, cy-3, 5):
        draw.rectangle((cx-1, y, cx+1, y+3), outline=BRONZE)
        draw.point((cx-1, y), fill=BRASS)
    draw.polygon(((cx-4, cy-1), (cx, cy-5), (cx+4, cy-1), (cx, cy+5)), fill=BRONZE)
    draw.point((cx-1, cy-2), fill=BRASS)
    for px, py in sorted(candles, key=lambda p: p[1]):
        draw.ellipse((px-3, py-2, px+3, py+2), fill=METAL_DARK)
        draw.ellipse((px-2, py-2, px+2, py), fill=BRASS)
        rectangle(draw, px-1, py-5, 3, 4, WAX)
        draw.point((px, py-6), fill=METAL_DARK)
    return Art("chandelier", x-cx, foot-85, art)


def railing():
    width = OPEN_RIGHT - OPEN_LEFT
    art = Image.new("RGBA", (width, 33))
    draw = ImageDraw.Draw(art)
    rectangle(draw, 0, 24, width, 9, STONE_DARK)
    rectangle(draw, 0, 23, width, 3, STONE_LIGHT)
    rectangle(draw, 0, 26, width, 3, STONE_SIDE)
    rectangle(draw, 0, 31, width, 2, GROUT)
    rectangle(draw, 0, 5, width, 4, METAL_DARK)
    rectangle(draw, 0, 5, width, 2, BRONZE)
    rectangle(draw, 0, 18, width, 2, METAL_DARK)
    for x in range(6, width-6, 8):
        rectangle(draw, x, 9, 2, 14, STONE_DARK)
        draw.point((x, 13), fill=BRONZE)
    for x in (*range(0, width-6, 32), width-7):
        rectangle(draw, x, 2, 7, 23, STONE_DARK)
        rectangle(draw, x+1, 3, 5, 18, STONE_SIDE)
        rectangle(draw, x+2, 3, 2, 18, STONE)
        draw.polygon(((x,2),(x+2,0),(x+6,0),(x+6,2)), fill=BRASS)
        rectangle(draw, x, 20, 7, 3, STONE)
    return Art("railing", OPEN_LEFT, RAIL_FOOT+1-art.height, art)


@cache
def asset(path):
    return Image.open(path).convert("RGBA")


def raster_hall(exploration, ground, box):
    """Draw static map furniture with the same depth order as on the ground floor."""
    left, top, right, bottom = box
    scene = Image.new("RGBA", (right-left, bottom-top), "#151621")
    ground_layers = layers(ground)
    atlases = {}
    for reference in ground["tilesets"]:
        file = exploration / "Maps" / reference["source"]
        tileset = load(file)
        atlases[reference["firstgid"]] = (tileset, asset((file.parent / tileset["image"]).resolve()))
    first_gids = sorted(atlases)

    @cache
    def tile(gid):
        first = first_gids[bisect_right(first_gids, gid)-1]
        tileset, image = atlases[first]
        column, row = (gid-first) % tileset["columns"], (gid-first) // tileset["columns"]
        step = TILE + tileset.get("spacing", 0)
        x = tileset.get("margin", 0) + column*step
        y = tileset.get("margin", 0) + row*step
        return image.crop((x, y, x+TILE, y+TILE))

    def tile_layer(name):
        data = ground_layers[name]["data"]
        for row in range(top//TILE, (bottom+TILE-1)//TILE):
            for col in range(left//TILE, (right+TILE-1)//TILE):
                gid = data[row*ground["width"]+col]
                if gid:
                    scene.alpha_composite(tile(gid), (col*TILE-left, row*TILE-top))

    for name in ("floor", "carpets", "walls", "props_back"):
        tile_layer(name)
    furniture = ground_layers["props_depth"]["objects"]
    doors = [obj for obj in ground_layers["entities"]["objects"] if obj["type"] == "door"]
    for obj in sorted(furniture+doors, key=lambda o: o["y"]+o["height"]+properties(o).get("depth_offset", 0)):
        x, y, w, h = (round(obj[k]) for k in ("x", "y", "width", "height"))
        if x+w <= left or x >= right or y+h <= top or y >= bottom or not obj.get("visible", True):
            continue
        p = properties(obj)
        if p.get("atrium_art") or p.get("hidden_fixture"):
            continue
        if obj["type"] == "atlas_sprite":
            _, sheet = atlases[p["tileset_firstgid"]]
            sx, sy, sw, sh = (p[f"source_{k}"] for k in ("x", "y", "width", "height"))
            image = sheet.crop((sx, sy, sx+sw, sy+sh))
        elif path := p.get("sprite_closed", p.get("sprite")):
            image = asset(exploration / path)
            if p.get("sprite_frames", 1) > 1:
                image = image.crop((0, 0, w, h))
        elif gid := obj.get("gid"):
            image = tile(gid)
            y -= h
        else:
            continue
        scene.alpha_composite(image.resize((w, h), Image.Resampling.NEAREST), (x-left, y-top))
    for name in ("props_front", "overhead"):
        tile_layer(name)
    return scene


def projection(exploration, ground, upper):
    floor = raster_hall(exploration, ground, (OPEN_LEFT, OPEN_TOP-DROP, OPEN_RIGHT, RAIL_FOOT-DROP))
    width, height = floor.size
    red, green, blue, alpha = ImageEnhance.Brightness(floor).enhance(.76).split()
    floor = Image.merge("RGBA", (red, green.point(lambda p: round(p*.96)), blue.point(lambda p: min(255, round(p*1.12))), alpha))
    ambient = Image.new("L", floor.size)
    shade = ImageDraw.Draw(ambient)
    for y in range(height):
        opacity = max(0, 88-y*3, 100-(height-1-y)*4)
        shade.line((0, y, width-1, y), fill=opacity)
    floor = Image.composite(Image.new("RGBA", floor.size, "#171321"), floor, ambient)
    walls = ImageDraw.Draw(floor)
    for x in (0, width-1):
        direction = 1 if x == 0 else -1
        walls.polygon(((x,0),(x+14*direction,43),(x+14*direction,height-32),(x,height-1)), fill="#2a2330")
        walls.line((x,0,x,height-1), fill=STONE_LIGHT)
        walls.line((x+direction,0,x+direction,height-1), fill=STONE_SIDE)
        walls.line((x+14*direction,43,x+14*direction,height-32), fill="#171923")
        for y in range(45, height-28, 12):
            walls.line((x+2*direction,y,x+13*direction,y+1), fill=GROUT)
    walls.line((0,0,width-1,0),fill=STONE_LIGHT)
    walls.line((1,1,width-2,1),fill=STONE_DARK)

    for x,y in CHANDELIERS:
        sx,sy=x-OPEN_LEFT,y+DROP-OPEN_TOP
        # An offset shadow on the rug puts each hanging fixture above the far floor.
        for factor, radius in ((.035,36),(.055,26),(.055,16)):
            patch = Image.new("L", floor.size)
            ImageDraw.Draw(patch).ellipse((sx-radius,sy-radius//2,sx+radius,sy+radius//2),fill=round(255*factor))
            floor = Image.composite(Image.new("RGBA",floor.size,"#e2a76e"),floor,patch)
        shadow = Image.new("L", floor.size)
        ImageDraw.Draw(shadow).ellipse((sx+2,sy-3,sx+35,sy+9),fill=107)
        floor = Image.composite(Image.new("RGBA",floor.size,"#16111b"),floor,shadow)

    def place(art):
        floor.alpha_composite(art.image, (art.x-OPEN_LEFT, art.y-OPEN_TOP))

    for foot in ARCADES:
        row = foot+DROP
        for x in PIERS:
            place(pier(x,row,above=True))
        for left,right in zip(PIERS,PIERS[1:]):
            place(arch(left,right,row))
    for x,y in CHANDELIERS:
        place(chandelier(x,y+DROP))
    upper_layers = layers(upper)
    floor_tiles, wall_tiles = (upper_layers[name]["data"] for name in ("floor", "walls"))
    alpha = floor.getchannel("A")
    mask = ImageDraw.Draw(alpha)
    for y in range(OPEN_TOP, RAIL_FOOT, TILE):
        for x in range(OPEN_LEFT, OPEN_RIGHT, TILE):
            i = (y//TILE)*upper["width"] + x//TILE
            if floor_tiles[i] or wall_tiles[i]:
                rectangle(mask, x-OPEN_LEFT, y-OPEN_TOP, x-OPEN_LEFT+TILE-1, y-OPEN_TOP+TILE-1, 0)
    floor.putalpha(alpha)
    return Art("projection",OPEN_LEFT,OPEN_TOP,floor)


def make_objects(map_data):
    """Replace generated objects in place, keeping IDs stable on repeated builds."""
    previous_ids = {}
    for layer in map_data["layers"]:
        if layer["type"] != "objectgroup":
            continue
        for obj in layer["objects"]:
            if key := properties(obj).get("atrium_art"):
                previous_ids[key] = obj["id"]
        layer["objects"] = [obj for obj in layer["objects"] if not properties(obj).get("atrium_art")]
    target = layers(map_data)

    def add(layer, key, name, kind, bounds, **values):
        if key in previous_ids:
            obj_id = previous_ids[key]
        else:
            obj_id = map_data["nextobjectid"]
            map_data["nextobjectid"] += 1
        x, y, width, height = bounds
        values["atrium_art"] = key
        attributes = [{"name": prop, "type": "string" if isinstance(value, str) else
                       "int" if isinstance(value, int) else "float", "value": value}
                      for prop, value in values.items()]
        obj = {"id": obj_id, "name": name, "type": kind, "visible": True,
               "x": x, "y": y, "width": width, "height": height, "properties": attributes}
        target[layer]["objects"].append(obj)
        return obj
    return add


def wall_at(map_data, px, py):
    walls = layers(map_data)["walls"]["data"]
    return walls[(py//TILE)*map_data["width"]+px//TILE] != 0


def validate_plan(ground, upper):
    if any(m["tilewidth"] != TILE or m["tileheight"] != TILE or
           m["width"]*TILE < OPEN_RIGHT or m["height"]*TILE <= RAIL_FOOT for m in (ground,upper)):
        raise ValueError("The atrium must fit inside both 16 × 16 tile maps")
    floor = layers(ground)["floor"]["data"]
    attic = layers(upper)
    boundary = next(o for o in attic["spawns"]["objects"] if o["name"]=="upper_landing")
    if not (OPEN_LEFT < boundary["x"] < OPEN_RIGHT and RAIL_FOOT < boundary["y"] <= RAIL_FOOT+20):
        raise ValueError("The upstairs landing no longer borders the mapped atrium")
    if not any(not attic["floor"]["data"][(y//TILE)*upper["width"]+x//TILE]
               for y in range(OPEN_TOP, RAIL_FOOT, TILE) for x in range(OPEN_LEFT, OPEN_RIGHT, TILE)):
        raise ValueError("The upstairs opening has no exposed area")
    obstacles = []
    for obj in layers(ground)["collision"]["objects"]:
        props = properties(obj)
        if not props.get("atrium_art"):
            obstacles.append({**obj, "x": props.get("vz_detail_base_x", obj["x"]),
                              "y": props.get("vz_detail_base_y", obj["y"])})
    for y in ARCADES:
        for x in PIERS[1:-1]:
            if not floor[(y//TILE)*ground["width"]+x//TILE] or wall_at(ground,x,y):
                raise ValueError(f"Pier at {(x,y)} must stand on the ground-floor hall")
            if any(o["x"] < x+7 and o["x"]+o["width"] > x-7 and
                   o["y"] < y+5 and o["y"]+o["height"] > y-7 for o in obstacles):
                raise ValueError(f"Pier at {(x,y)} overlaps a pre-existing collision")


def build(exploration):
    rooms = exploration / "Maps"
    ground = load(rooms / GROUND)
    upper = load(rooms / UPPER)
    validate_plan(ground, upper)
    ground_object, upper_object = make_objects(ground), make_objects(upper)
    images = {}

    def sprite(add, key, name, art, **props):
        file = art.key + ".png"
        images[file] = art.image
        add("props_depth", key, name, "sprite", art.bounds, sprite=(PACK/file).as_posix(), **props)

    for row, y in enumerate(ARCADES, 1):
        for index, x in enumerate(PIERS):
            art = pier(x,y)
            solid = 0 < index < len(PIERS)-1
            geometry = {"footprint_x": x-7, "footprint_y": y-7,
                        "footprint_width": 14/TILE, "footprint_depth": 12/TILE} if solid else {}
            sprite(ground_object, f"pier_{row}_{index}", "Каменная колонна аркады", art, **geometry)
            if solid:
                ground_object("collision", f"foot_{row}_{index}", "Основание колонны", "",
                              (x-7,y-7,14,12))
    map_editing.apply_details((rooms / GROUND).with_suffix(".details.json"), ground, atrium=True)

    sprite(upper_object, "projection", "Холл этажом ниже", projection(exploration,ground,upper), depth_offset=-500)
    sprite(upper_object, "railing", "Перила галереи", railing(), depth_offset=-1)
    upper_object("triggers", "camera", "Вид на двухэтажный холл", "camera_focus",
                 (OPEN_LEFT+8,RAIL_FOOT,OPEN_RIGHT-OPEN_LEFT-16,20), anchor_y=1071)
    return {rooms / GROUND: ground, rooms / UPPER: upper}, images


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exploration", type=Path, default=EXPLORATION, help="target exploration assets folder")
    parser.add_argument("--check", action="store_true", help="compare generated objects and pixels without writing")
    args = parser.parse_args()
    maps, images = build(args.exploration)
    pack = args.exploration/PACK
    palette_colors = sorted({pixel[:3] for key, image in images.items() if key != "projection.png"
                             for _, pixel in image.getcolors(256) if pixel[3]})
    palette = args.exploration/"Palettes/hall_atrium.gpl"
    palette_text = "GIMP Palette\nName: Mansion atrium\nColumns: 8\n" + "".join(
        f"{r:3} {g:3} {b:3}\n" for r,g,b in palette_colors)
    if args.check:
        changed = [path for path, map_data in maps.items() if load(path) != map_data]
        changed.extend(pack/key for key,image in images.items() if not (pack/key).exists() or
                       any(band.getbbox() for band in ImageChops.difference(asset(pack/key),image).split()))
        if not palette.exists() or palette.read_text() != palette_text:
            changed.append(palette)
        if changed:
            parser.exit(1, "Rebuild the atrium resources:\n" + "\n".join(str(path) for path in changed) + "\n")
    else:
        pack.mkdir(parents=True,exist_ok=True)
        for key,image in images.items():
            image.save(pack/key)
        palette.write_text(palette_text)
        for path,map_data in maps.items():
            path.write_text(json.dumps(map_data, ensure_ascii=False, indent=2)+"\n")
    print("Verified the two-floor atrium" if args.check else "Built the two-floor atrium")


if __name__ == "__main__":
    main()
