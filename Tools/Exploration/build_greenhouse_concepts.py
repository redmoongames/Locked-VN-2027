#!/usr/bin/env python3
"""Publish editable samples and an offline catalog after build_mari_wing.py."""
import json
from collections import deque
from html import escape
from pathlib import Path
from shutil import copyfile
from zipfile import ZIP_DEFLATED, ZipFile

from PIL import Image, ImageDraw, ImageFont

from greenhouse_concept_art import THEMES, prop_id
from mari_wing_art import TILE
from mounted_art import mount_metadata


ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "Assets/Mansion"
BUNDLE = ROOT / "Output/Mari-Greenhouse-Concept-Assets"
EXPLORATION = BUNDLE / "exploration"
ATLAS = Path("Props/Sprites/tiles/greenhouse_concepts/terrain.tsj")
ARCHIVE = BUNDLE.parent / "mari-greenhouse-concept-assets.zip"
ROOM_WIDTH, ROOM_HEIGHT = 20, 10
WIDTH, HEIGHT = ROOM_WIDTH + 2, ROOM_HEIGHT + 2
AISLE = range(8, 11)
LAYOUTS = {
    "rose": (
        "Шпалера и фонарь у входа, розы и стол для обрезки слева, витрина с отдельным кустом справа.",
        {"trellis": (1, 0), "sconce": (7, 0), "tags": (16, 0)},
        {"long_bed": (4, 3), "mixed_bed": (12, 4), "standard": (16, 3),
         "table": (1, 4, "side"), "cabinet": (18, 2)}, {},
        ((2, 4), (6, 6), (11, 6), (15, 7)),
    ),
    "nursery": (
        "Слева стол для пересадки и открытая грядка, справа стеклянные мини-парники и ящики для рассады.",
        {"tools": (1, 0), "seeds": (15, 0), "gauge": (18, 0)},
        {"bench": (1, 2), "tray": (1, 4), "bed": (3, 6),
         "cold_frame": (12, 2, "side"), "long_frame": (16, 3), "crates": (16, 8)}, {},
        ((2, 3), (3, 5), (11, 4), (16, 7)),
    ),
    "water": (
        "Вентили, бочка и резервуар собраны справа. Грядки слева, решётка для стока у южной стены.",
        {"hose": (11, 0), "pipe": (14, 0), "gutter": (18, 0)},
        {"small_bed": (2, 3), "long_bed": (1, 7, "side"), "barrel": (18, 2),
         "cistern": (14, 3), "can": (12, 5)}, {"drain": (18, 8)},
        ((4, 6), (13, 5), (16, 5), (17, 7), (18, 7), (17, 8), (19, 8)),
    ),
    "night": (
        "Ночные цветы и колпаки слева. Под фрамугой справа стоят высокая витрина и столик с лампой.",
        {"vent": (11, 0), "specimens": (13, 0), "moth": (17, 0)},
        {"cloches": (1, 3), "bed": (3, 6), "case": (13, 4),
         "lamp": (17, 4), "specimen": (1, 7)}, {},
        ((11, 2), (12, 3), (14, 3), (16, 5)),
    ),
    "storm": (
        "У треснувшей фрамуги справа стоят укрытая грядка, ремонтный стол и доски. Слева сохранившиеся посадки.",
        {"window": (11, 0), "blind": (15, 0), "bell": (6, 0)},
        {"roses": (3, 4, "side"), "herbs": (2, 7, "side"), "frame": (12, 2, "side"),
         "bench": (13, 6), "boards": (18, 5)}, {"shards": (16, 8)},
        ((2, 3), (1, 6), (12, 5), (15, 7), (17, 8), (18, 7)),
    ),
}
CATEGORIES = {
    "objects": ("Предметы на полу", "Основание"),
    "floor_objects": ("Детали на полу", "Покрытие"),
    "wall_objects": ("Предметы на стене", "Крепление"),
}
CSS = """
:root{color-scheme:dark;--bg:#181c19;--card:#242a24;--line:#3a4439;--ink:#eeeee3;--dim:#bfc7b8;--accent:#d9b795}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.5 system-ui,sans-serif}
main{max-width:1160px;margin:auto;padding:32px clamp(16px,4vw,48px) 72px}
h1,h2{font-family:Georgia,serif;font-weight:normal;line-height:1.04;margin:0 0 16px}
h1{font-size:clamp(42px,8vw,78px)}h2{font-size:clamp(34px,6vw,54px)}h3{margin:26px 0 10px}
p{color:var(--dim);margin:0 0 16px;max-width:72ch}a{color:var(--accent);text-underline-offset:3px}
nav{display:flex;flex-wrap:wrap;gap:8px 18px;margin:20px 0 0}article{border-top:1px solid var(--line);margin-top:42px;padding-top:32px}
.room{width:min(100%,880px);margin:0}.room img{width:100%;display:block;border:1px solid var(--line)}
.room figcaption{display:flex;flex-wrap:wrap;justify-content:space-between;gap:6px 16px;color:var(--dim);margin-top:8px}
.room-image{position:relative}.room-image::after{position:absolute;inset:1px;content:"";pointer-events:none;display:none;
background-image:linear-gradient(to right,#fff3 1px,transparent 1px),linear-gradient(to bottom,#fff3 1px,transparent 1px);
background-size:calc(100% / 22) calc(100% / 12)}
.room:has(input:checked) .room-image::after{display:block}
.tiles{display:grid;grid-template-columns:repeat(auto-fill,minmax(112px,1fr));gap:7px}
.tiles figure{margin:0;background:var(--card);border:1px solid var(--line);padding:8px;font-size:13px;color:var(--dim)}
.tiles img{width:32px;height:32px;display:block;margin-bottom:4px}img{image-rendering:pixelated}
.cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,302px),1fr));gap:10px}
.card{background:var(--card);border:1px solid var(--line);padding:12px}.card h4{margin:0 0 12px}
.views{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}.view{margin:0;min-width:0}
.well{height:166px;display:flex;align-items:end;justify-content:center;background:#171c18;padding:6px;overflow:hidden}.well a{max-width:100%;display:flex;align-items:end}
.view img{width:calc(var(--cols) * 24px);height:calc(var(--rows) * 24px);max-width:100%;object-fit:contain;object-position:bottom;
background-image:linear-gradient(to right,#b3c2a823 1px,transparent 1px),linear-gradient(to bottom,#b3c2a823 1px,transparent 1px);
background-size:calc(100% / var(--cols)) calc(100% / var(--rows))}
.view figcaption{font-size:13px;line-height:1.45;margin-top:8px;color:var(--dim)}.view strong{display:block;color:var(--ink);font-size:15px}
@media(max-width:350px){.well{height:148px}.view img{width:calc(var(--cols) * 20px);height:calc(var(--rows) * 20px)}}
"""


def write_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def copy_asset(path):
    target = EXPLORATION / path
    target.parent.mkdir(parents=True, exist_ok=True)
    copyfile(SOURCE / path, target)


def properties(**values):
    return [{"name": key, "type": "int" if isinstance(value, int) else "string", "value": value}
            for key, value in values.items()]


def cells(x, y, columns, rows):
    return {(col, row) for row in range(y, y + rows) for col in range(x, x + columns)}


def make_map(theme, order, catalog):
    description, walls, objects, decals, details = LAYOUTS[theme]
    ground = [0] * (WIDTH * HEIGHT)
    walls_data = ground.copy()
    layers = []
    next_id = 1

    def layer(name, layer_type, **payload):
        layers.append(dict(id=len(layers) + 1, name=name, type=layer_type, x=0, y=0,
                           opacity=1, visible=True, **payload))
        return layers[-1]

    def put(data, x, y, tile):
        data[(y + 1) * WIDTH + x + 1] = order * 16 + tile + 1

    for y in range(ROOM_HEIGHT + 1):
        for x in range(-1, ROOM_WIDTH + 1):
            if x in (-1, ROOM_WIDTH):
                put(walls_data, x, y, 13)
            elif x in AISLE and y in (0, 1, ROOM_HEIGHT):
                put(ground, x, y, 14)
            elif y == ROOM_HEIGHT:
                put(walls_data, x, y, 12)
            elif y < 2:
                put(walls_data, x, y, 4 + y * 4 + x % 4)
            else:
                put(ground, x, y, (x * 3 + y * 5 + x * y) % 4)
    for x, y in details:
        assert ground[(y + 1) * WIDTH + x + 1]
        put(ground, x, y, 15)

    layer("floor", "tilelayer", data=ground, width=WIDTH, height=HEIGHT)
    layer("walls", "tilelayer", data=walls_data, width=WIDTH, height=HEIGHT)
    props = layer("props_depth", "objectgroup", draworder="index", objects=[])["objects"]
    collision = layer("collision", "objectgroup", draworder="index", objects=[])["objects"]
    spawns = layer("spawns", "objectgroup", draworder="index", objects=[])["objects"]
    for name in ("triggers", "entities"):
        layer(name, "objectgroup", draworder="index", objects=[])

    def add(target, name, x, y, width, height, kind="", **metadata):
        nonlocal next_id
        target.append(dict(id=next_id, name=name, type=kind, x=x, y=y, width=width,
                           height=height, rotation=0, visible=True, properties=properties(**metadata)))
        next_id += 1

    floor_cells = {(x, y) for y in range(ROOM_HEIGHT + 1) for x in range(ROOM_WIDTH)
                   if ground[(y + 1) * WIDTH + x + 1]}
    aisle_cells = {(x, y) for x in AISLE for y in range(ROOM_HEIGHT + 1)}
    used_floor, used_wall, used_decals = set(), set(), set()
    for category, placements in (("wall_objects", walls), ("floor_objects", decals), ("objects", objects)):
        for key, position in placements.items():
            x, y, *orientation = position
            facing = orientation[0] if orientation else "front"
            asset_id = prop_id(theme, key)
            entry = catalog[category][asset_id]
            view = entry["views"][facing]
            w, h = view["size"]
            columns, rows = view["footprint"]
            px, py = (x + 1) * TILE, (y + 1) * TILE
            area = cells(x, y, columns, rows)
            if category == "wall_objects":
                assert area.isdisjoint(used_wall), asset_id
                assert all(walls_data[(row + 1) * WIDTH + col + 1] for col, row in area), asset_id
                used_wall.update(area)
                metadata = mount_metadata("wall_object", asset_id, facing, w, h, px, py)
            elif category == "floor_objects":
                assert area <= floor_cells and area.isdisjoint(used_decals | aisle_cells), asset_id
                used_decals.update(area)
                metadata = dict(floor_object_id=asset_id, facing=facing, depth_offset=-100)
            else:
                assert area <= floor_cells and area.isdisjoint(used_floor | used_decals | aisle_cells), asset_id
                used_floor.update(area)
                metadata = dict(furniture_id=asset_id, facing=facing, footprint_x=px,
                                footprint_y=py, footprint_width=columns, footprint_depth=rows)
                add(collision, entry["name"], px, py, columns * TILE, rows * TILE)
                py += rows * TILE - h
            add(props, entry["name"], px, py, w, h, "sprite", sprite=view["sprite"], **metadata)
    for x, y, w, h in ((0, 0, WIDTH, 1), (0, 1, 1, HEIGHT - 1), (WIDTH - 1, 1, 1, HEIGHT - 1),
                       (1, 1, AISLE.start, 2), (AISLE.stop + 1, 1, ROOM_WIDTH - AISLE.stop, 2),
                       (1, HEIGHT - 1, AISLE.start, 1),
                       (AISLE.stop + 1, HEIGHT - 1, ROOM_WIDTH - AISLE.stop, 1)):
        add(collision, "Стена или пустота", x * TILE, y * TILE, w * TILE, h * TILE, "wall")
    add(spawns, "start", 10 * TILE + TILE // 2, 10 * TILE + TILE // 2, 0, 0)

    walkable = floor_cells - used_floor
    reached = {(9, ROOM_HEIGHT)}
    queue = deque(reached)
    while queue:
        x, y = queue.popleft()
        for neighbor in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if neighbor in walkable and neighbor not in reached:
                reached.add(neighbor)
                queue.append(neighbor)
    assert reached == walkable, (theme, walkable - reached)
    assert aisle_cells <= reached, theme

    return dict(type="map", version="1.10", tiledversion="1.11.0", orientation="orthogonal",
                renderorder="right-down", infinite=False, width=WIDTH, height=HEIGHT,
                tilewidth=TILE, tileheight=TILE, nextlayerid=len(layers)+1, nextobjectid=next_id,
                backgroundcolor="#181c19", layers=layers,
                properties=properties(title=THEMES[theme].title, description=description,
                                      logical_width=ROOM_WIDTH, logical_height=ROOM_HEIGHT),
                tilesets=[dict(firstgid=1, source=f"../{ATLAS.as_posix()}")])


def render_room(room, atlas, columns):
    art = Image.new("RGBA", (WIDTH * TILE, HEIGHT * TILE), "#181c19")
    for layer in room["layers"]:
        if layer["type"] == "tilelayer":
            for index, gid in enumerate(layer["data"]):
                if gid:
                    u, v = ((gid - 1) % columns) * TILE, ((gid - 1) // columns) * TILE
                    tile = atlas.crop((u, v, u + TILE, v + TILE))
                    art.alpha_composite(tile, ((index % WIDTH) * TILE, (index // WIDTH) * TILE))
        if layer["name"] == "props_depth":
            def meta(obj):
                return {item["name"]: item["value"] for item in obj["properties"]}

            def depth(obj):
                return obj["y"] + obj["height"] + meta(obj).get("depth_offset", 0)

            for obj in sorted(layer["objects"], key=depth):
                sprite = Image.open(EXPLORATION / meta(obj)["sprite"]).convert("RGBA")
                art.alpha_composite(sprite, (obj["x"], obj["y"]))
    return art


def render_overview(rooms):
    card_w, card_h = WIDTH * TILE, HEIGHT * TILE
    pad, gutter, label = 14, 10, 28
    sheet = Image.new("RGB", (card_w * 2 + pad * 2 + gutter, (card_h + label) * 3 + pad * 2 + gutter * 2),
                      "#181c19")
    font = ImageFont.truetype(ROOT / "Assets/Fonts/Montserrat-Regular.ttf", size=16)
    draw = ImageDraw.Draw(sheet)
    for index, (theme, art) in enumerate(rooms.items()):
        x = pad + index % 2 * (card_w + gutter)
        y = pad + index // 2 * (card_h + label + gutter)
        draw.text((x, y + 1), THEMES[theme].title, fill="#ecede1", font=font)
        sheet.paste(art, (x, y + label))
    sheet.save(BUNDLE / "overview.png")


def card(entry, label):
    diagrams = []
    for facing, title in (("front", "Спереди"), ("side", "Сбоку")):
        view = entry["views"][facing]
        width, height = (axis // TILE for axis in view["size"])
        columns, rows = view["footprint"]
        path = escape(view["sprite"])
        diagrams.append(f"""<figure class="view">
  <div class="well"><a href="exploration/{path}" aria-label="PNG · {title}"><img src="exploration/{path}"
    alt="{escape(entry['name'])} · {title.lower()}" style="--cols:{width};--rows:{height}" loading="lazy"></a></div>
  <figcaption><strong>{title}</strong>Спрайт {width} × {height}<br>{label} {columns} × {rows}</figcaption>
</figure>""")
    return f"<div class='card'><h4>{escape(entry['name'])}</h4><div class='views'>{''.join(diagrams)}</div></div>"


def gallery(catalog, tileset):
    links = " ".join(f'<a href="#{key}">{item.title}</a>' for key, item in THEMES.items())
    sections = []
    for order, (theme, info) in enumerate(THEMES.items()):
        tiles = []
        for tile in tileset["tiles"][order * 16:(order + 1) * 16]:
            index = tile["id"]
            name = escape(tile["properties"][0]["value"].split(" · ", 1)[1])
            tiles.append(f'<figure><img src="previews/tiles/{index}.png" alt="" loading="lazy">{name}</figure>')
        cards = []
        for category, (heading, label) in CATEGORIES.items():
            entries = (card(entry, label) for key, entry in catalog[category].items()
                       if key.startswith(f"greenhouse_concept_{theme}_"))
            contents = "".join(entries)
            if contents:
                cards.append(f"<h3>{heading}</h3><div class='cards'>{contents}</div>")
        sections.append(f"""
<article id="{theme}">
  <h2>{info.title}</h2><p>{LAYOUTS[theme][0]}</p>
  <figure class="room"><div class="room-image"><img src="previews/{theme}.png" alt="Расстановка · {info.title}"></div>
    <figcaption><label><input type="checkbox"> Показать сетку</label>
      <a href="exploration/Maps/mari_greenhouse_{theme}.tmj">Карта .tmj</a></figcaption>
  </figure>
  <h3>Тайлы 1 × 1</h3><div class="tiles">{''.join(tiles)}</div>
  {''.join(cards)}
</article>""")
    return f"""<!doctype html>
<html lang="ru"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Парник Мари · Игровые спрайты</title><style>{CSS}</style></head><body>
<main><header><h1>Парник Мари</h1>
  <p>Пять наборов для комнаты 20 × 10 клеток. 80 тайлов и 43 предмета, каждый в двух ракурсах.</p>
  <p>Клетка — 16 × 16 px. Размер спрайта записан как ширина × высота изображения.
     Основание показывает ширину × глубину на полу, крепление — ширину × высоту на стене.</p>
  <p><a href="exploration/{ATLAS.with_suffix('.png').as_posix()}">Атлас PNG</a> ·
     <a href="exploration/{ATLAS.as_posix()}">Тайлсет TSJ</a> ·
     <a href="exploration/Props/Sprites/catalog.json">Каталог JSON</a></p>
  <nav aria-label="Варианты парника">{links}</nav>
</header>{''.join(sections)}</main></body></html>
"""


def main():
    full_catalog = json.loads((SOURCE / "Props/Sprites/catalog.json").read_text(encoding="utf-8"))
    catalog = {category: {key: entry for key, entry in entries.items() if key.startswith("greenhouse_concept_")}
               for category, entries in full_catalog.items()}
    for category, entries in catalog.items():
        for key, entry in entries.items():
            canvases = {}
            for facing, view in entry["views"].items():
                sprite = Path(view["sprite"])
                with Image.open(SOURCE / sprite) as art:
                    assert art.size == tuple(view["size"]) and all(axis % TILE == 0 for axis in art.size), key
                    columns, rows = view["footprint"]
                    assert columns * TILE == art.width and rows * TILE <= art.height, key
                    assert not any(art.getchannel("A").histogram()[1:255]), key
                    canvases[facing] = art.tobytes()
                copy_asset(sprite)
            assert canvases["front"] != canvases["side"], key
            front, side = entry["views"]["front"]["footprint"], entry["views"]["side"]["footprint"]
            assert side == ([1, front[1]] if category == "wall_objects" else front[::-1]), key
    write_json(EXPLORATION / "Props/Sprites/catalog.json", catalog)

    copy_asset(ATLAS)
    copy_asset(ATLAS.with_suffix(".png"))
    tileset = json.loads((EXPLORATION / ATLAS).read_text(encoding="utf-8"))
    atlas = Image.open(EXPLORATION / ATLAS.with_suffix(".png")).convert("RGBA")
    columns = tileset["columns"]
    assert tileset["tilewidth"] == tileset["tileheight"] == TILE
    assert tileset["tilecount"] == len(tileset["tiles"]) == len(THEMES) * 16
    previews = BUNDLE / "previews"
    (previews / "tiles").mkdir(parents=True, exist_ok=True)
    for n in range(tileset["tilecount"]):
        u, v = (n % columns) * TILE, (n // columns) * TILE
        atlas.crop((u, v, u + TILE, v + TILE)).save(previews / "tiles" / f"{n}.png")
    rooms = {}
    for order, theme in enumerate(THEMES):
        room = make_map(theme, order, catalog)
        write_json(EXPLORATION / "Maps" / f"mari_greenhouse_{theme}.tmj", room)
        art = rooms[theme] = render_room(room, atlas, columns)
        art.resize((art.width * 2, art.height * 2), Image.Resampling.NEAREST).save(previews / f"{theme}.png")
    render_overview(rooms)
    (BUNDLE / "index.html").write_text(gallery(catalog, tileset), encoding="utf-8")
    with ZipFile(ARCHIVE, "w", compression=ZIP_DEFLATED) as archive:
        for path in sorted(BUNDLE.rglob("*")):
            if path.is_file():
                archive.write(path, path.relative_to(BUNDLE.parent))
    print(f"{len(rooms)} rooms, {tileset['tilecount']} tiles, {sum(map(len, catalog.values()))} props")
    print(ARCHIVE)


if __name__ == "__main__":
    main()
