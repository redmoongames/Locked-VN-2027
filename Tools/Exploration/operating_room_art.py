"""Grid-aligned equipment and ceramic tiles for the operating room."""

from pathlib import Path

from PIL import Image

from mari_wing_art import Furniture, FurnitureView, TILE, image


INK = "#26303a"
STEEL_DARK = "#424f5b"
STEEL = "#647782"
STEEL_LIGHT = "#8c9fa1"
ENAMEL = "#c5cdc1"
MINT = "#9eb8a9"
GREEN = "#5f8178"
GLASS = "#344e59"
TUBE = "#789b94"
AMBER = "#d1a569"
RED = "#ae6a69"
SOURCE = Path(__file__).with_name("sources") / "operating-room"


def trolley(view):
    for x, y in ((2, 2), (27, 2), (2, 11), (27, 11)):
        view.oval((x, y, x + 3, y + 3), 0, INK)
        view.block((x, y, x + 2, y + 2), 1, 16, STEEL_LIGHT, STEEL)
    view.block((2, 2, 30, 14), 3, 5, STEEL, STEEL_DARK)
    view.block((7, 4, 25, 12), 5, 11, GREEN, GLASS)
    view.surface((14, 11, 18, 12), 10, STEEL_LIGHT)
    view.block((1, 1, 31, 15), 14, 17, STEEL_LIGHT, STEEL)
    view.surface((3, 3, 29, 13), 17, STEEL_DARK)
    view.surface((3, 3, 19, 13), 17, GLASS, INK)
    for x in (6, 12, 16):
        view.surface((x, 5, x+1, 10), 17, ENAMEL)
        view.oval((x-2, 8, x+2, 12), 17, STEEL_LIGHT, INK)
    view.block((21, 4, 28, 12), 17, 21, ENAMEL, STEEL)
    view.oval((21, 4, 28, 12), 22, STEEL_LIGHT, INK)
    view.surface((23, 7, 26, 9), 23, ENAMEL)


def scrub_sink(view):
    for x, y in ((3, 2), (27, 2), (3, 11), (27, 11)):
        view.block((x, y, x + 2, y + 2), 0, 15, STEEL_LIGHT, STEEL_DARK)
    view.block((1, 1, 31, 15), 9, 17, ENAMEL, STEEL)
    view.surface((2, 2, 30, 14), 17, STEEL_LIGHT)
    view.oval((4, 4, 27, 13), 17, STEEL_DARK, GLASS)
    view.oval((6, 5, 25, 12), 17, "#6f8e93")
    view.oval((14, 8, 18, 11), 17, STEEL_DARK)
    for x in (8, 21):
        view.block((x, 2, x+3, 5), 17, 22, STEEL_LIGHT, STEEL)
        view.surface((x-1, 3, x+4, 4), 22, ENAMEL)
    view.block((14, 1, 17, 4), 17, 25, STEEL_LIGHT, STEEL)
    view.block((14, 3, 17, 8), 23, 25, ENAMEL, STEEL)
    view.block((3, 10, 29, 12), 3, 5, STEEL_LIGHT, STEEL)
    if not view.side:
        x, _, right, front = view.bounds((1, 1, 31, 15), 17)
        view.draw.line((x+4, front+7, x+11, front+7), fill="#836452")
        view.draw.line((right-8, front+7, right-3, front+7), fill="#836452")


def iv_stand(view):
    view.surface((2, 7, 14, 9), 1, STEEL)
    view.surface((7, 2, 9, 14), 1, STEEL)
    view.oval((5, 5, 11, 11), 2, STEEL_DARK, INK)
    view.block((7, 7, 9, 9), 1, 35, STEEL_LIGHT, STEEL_LIGHT)
    view.surface((3, 7, 13, 9), 35, STEEL_LIGHT, INK)
    x, y, _, _ = view.bounds((10, 7, 11, 8), 28)
    view.draw.rounded_rectangle((x - 3, y - 4, x + 2, y + 6), radius=2, fill=MINT, outline=INK)
    view.draw.line((x - 2, y + 2, x + 1, y + 2), fill=ENAMEL)
    view.draw.line((x, y + 7, x, y + 15, x - 2, y + 19), fill=TUBE)


def cabinet(view):
    view.block((2, 2, 30, 14), 1, 39, STEEL_LIGHT, STEEL)
    view.surface((3, 3, 29, 13), 39, MINT)
    left, _, right, front = view.bounds((2, 2, 30, 14), 39)
    width = right - left + 1
    view.draw.rectangle((left + 2, front + 4, right - 2, front + 23), fill=GLASS, outline=INK)
    view.draw.line((left + 3, front + 12, right - 3, front + 12), fill=STEEL_LIGHT)
    for x in range(left + 4, right - 2, 5):
        view.draw.rectangle((x, front + 7, x + 2, front + 11), fill=MINT)
        view.draw.rectangle((x, front + 17, x + 1, front + 21), fill=ENAMEL)
    if width > 15:
        middle = (left + right) // 2
        view.draw.line((middle, front + 3, middle, front + 24), fill=STEEL_LIGHT)
    view.draw.rectangle((left + 2, front + 26, right - 2, front + 35), fill=STEEL_DARK, outline=INK)
    view.draw.line((left + 4, front + 28, min(left + 9, right - 3), front + 28), fill=STEEL_LIGHT)


def xray_viewer():
    art, d = image((32, 16))
    d.rounded_rectangle((1, 1, 30, 14), radius=2, fill=STEEL, outline=INK)
    d.rectangle((3, 3, 27, 12), fill="#a0bcb5", outline=GLASS)
    for left in (5, 16):
        d.rectangle((left, 4, left + 8, 11), fill="#456270")
        d.line((left + 4, 5, left + 4, 10), fill=ENAMEL)
        for y in (6, 8, 10):
            d.line((left + 2, y, left + 6, y), fill=STEEL_LIGHT)
    d.point((29, 4), fill=AMBER)
    return art


def double_xray_viewer():
    art, d = image((48, 32))
    d.rounded_rectangle((1, 1, 46, 30), radius=2, fill=STEEL_DARK, outline=INK)
    d.line((4, 3, 43, 3), fill=STEEL_LIGHT)
    for x in (4, 24):
        d.rectangle((x, 5, x+19, 23), fill=GLASS, outline=STEEL)
        d.line((x+1, 22, x+18, 22), fill=TUBE)
    d.line((14, 7, 14, 20), fill=MINT)
    for y, length in ((9, 5), (11, 6), (13, 6), (15, 5), (17, 4)):
        d.line((14-length, y-1, 13, y+1, 15, y+1, 14+length, y-1), fill=TUBE)
    d.ellipse((30, 7, 40, 17), fill=TUBE)
    d.polygon(((32, 13), (31, 16), (30, 17), (32, 18),
               (32, 20), (37, 20), (38, 15)), fill=TUBE)
    d.rectangle((33, 13, 34, 14), fill=GLASS)
    d.point((32, 16), fill=GLASS)
    for x, color in ((32, AMBER), (37, RED), (42, GREEN)):
        d.rectangle((x-1, 25, x+2, 28), fill=INK)
        d.point((x, 26), fill=color)
    return art


def oxygen_panel():
    art, d = image((32, 16))
    d.rectangle((1, 4, 30, 11), fill=STEEL_DARK, outline=INK)
    d.line((2, 5, 29, 5), fill=STEEL_LIGHT)
    for x, color in ((7, GREEN), (15, AMBER), (23, RED)):
        d.ellipse((x - 2, 6, x + 2, 10), fill=color, outline=INK)
        d.point((x, 7), fill=ENAMEL)
    return art


def procedure_chart():
    art, d = image((16, 16))
    d.rectangle((3, 2, 13, 14), fill=STEEL_DARK, outline=INK)
    d.rectangle((4, 3, 12, 13), fill=ENAMEL)
    d.rectangle((6, 1, 10, 4), fill=STEEL, outline=INK)
    for y in (7, 9, 11):
        d.line((6, y, 10, y), fill=GREEN)
    return art


def surgical_light():
    art, d = image((32, 32))
    d.ellipse((12, 0, 19, 5), fill=STEEL, outline=INK)
    d.line((15, 4, 15, 10, 22, 14), fill=INK, width=5)
    d.line((15, 4, 15, 10, 22, 14), fill=STEEL, width=3)
    d.line((15, 5, 15, 9, 21, 13), fill=STEEL_LIGHT)
    d.ellipse((3, 13, 28, 28), fill=STEEL_DARK, outline=INK)
    d.ellipse((4, 15, 27, 24), fill=STEEL_LIGHT, outline=INK)
    d.ellipse((6, 18, 25, 27), fill="#aec5be", outline=STEEL)
    for x, y in ((10, 21), (15, 20), (20, 21), (15, 24)):
        d.ellipse((x, y, x + 2, y + 2), fill="#e1ead5")
    return art


def floor_drain():
    art, d = image((16, 16))
    d.rectangle((2, 2, 13, 13), fill=STEEL, outline=INK)
    d.rectangle((4, 4, 11, 11), fill=INK)
    for y in (5, 7, 9, 11):
        d.line((4, y, 11, y), fill=STEEL_LIGHT)
    return art


def rubber_mat():
    art, d = image((32, 16))
    d.rounded_rectangle((1, 2, 30, 13), radius=2, fill="#344c4c", outline=INK)
    d.rectangle((3, 4, 28, 11), outline="#526b67")
    for x in range(5, 28, 3):
        d.line((x, 5, x, 10), fill="#415d58")
    return art


def operating_sprites():
    """Return sprites keyed by catalog category, name and grid footprint."""
    with Image.open(SOURCE / "table-3x3-front.png") as front, Image.open(SOURCE / "table-3x3-side.png") as side:
        furniture = {"operating_table": ("Операционный стол", {
            "front": (front.convert("RGBA"), (3, 3)),
            "side": (side.convert("RGBA"), (3, 3)),
        })}
    for key, name, width, depth, rise, draw in (
        ("clinical_trolley", "Тележка с инструментами", 2, 1, 24, trolley),
        ("clinical_scrub_sink", "Мойка для рук", 2, 1, 27, scrub_sink),
        ("clinical_iv_stand", "Стойка для капельницы", 1, 1, 36, iv_stand),
        ("clinical_cabinet", "Шкаф для стерильных материалов", 2, 1, 40, cabinet),
    ):
        spec = Furniture(name, width, depth, rise)
        views = {}
        for variant, side in (("front", False), ("side", True)):
            columns, rows = spec.floor(side)
            art, paint = image((columns*TILE, rows*TILE + rise))
            draw(FurnitureView(paint, spec, side))
            views[variant] = (art, (columns, rows))
        furniture[key] = (name, views)

    floor = {}
    for key, name, draw in (
        ("clinical_drain", "Напольный слив", floor_drain),
        ("clinical_mat", "Резиновый коврик", rubber_mat),
    ):
        front = draw()
        views = {"front": front, "side": front.transpose(Image.Transpose.ROTATE_270)}
        floor[key] = (name, {view: (art, (art.width//TILE, art.height//TILE)) for view, art in views.items()})
    return {
        "objects": furniture,
        "floor_objects": floor,
        "wall_objects": {
            "clinical_xray_viewer": ("Панель для рентгеновских снимков", {
                "2x1": (xray_viewer(), (2, 1)), "3x2": (double_xray_viewer(), (3, 2)),
            }),
            "clinical_oxygen_panel": ("Настенная панель с разъёмами", {"2x1": (oxygen_panel(), (2, 1))}),
            "clinical_chart": ("Карта пациента", {"1x1": (procedure_chart(), (1, 1))}),
        },
        "hanging_objects": {
            "clinical_surgical_light": ("Операционный светильник", {"2x2": (surgical_light(), (2, 2))}),
        },
    }


def clinical_tiles():
    """Four floor variants and four sets of two wall courses."""
    tiles = []
    for i, label in enumerate(("Чистая", "Потёртая", "Со сколом", "С сеткой трещин")):
        art, d = image((TILE, TILE))
        d.rectangle((0, 0, 15, 15), fill="#53646b")
        d.rectangle((1, 1, 14, 14), fill=("#7e9090", "#788987", "#81948e", "#778a89")[i])
        d.line((1, 1, 14, 1), fill="#a0b1aa")
        d.line((1, 14, 14, 14), fill="#687c7e")
        d.point((4 + i*2, 6 + i), fill="#8b9b95")
        if i >= 2:
            d.line((2, 13, 4, 11, 7, 11), fill="#607677")
        if i == 3:
            d.line((10, 2, 10, 4, 12, 6), fill="#667a7b")
        tiles.append((f"Керамогранит · {label.lower()}", art))
    labels = ("чистая", "потёртая", "со сколом", "с трещиной")
    for course in range(2):
        for i, label in enumerate(labels):
            art, d = image((TILE, TILE))
            face = ("#a7b7ad", "#a0b1a7", "#adbbb1", "#9eafa5")[i]
            d.rectangle((0, 0, 15, 15), fill=face)
            for y in (0, 8):
                d.line((0, y, 15, y), fill="#677e7d")
                d.line((0, y + 1, 15, y + 1), fill="#c0cbc0")
                x = 8 if y == 0 else 0
                d.line((x, y + 1, x, y + 7), fill="#778c87")
            if i == 2:
                d.polygon(((2, 3), (6, 3), (5, 6), (2, 7)), fill="#879a95")
            if i == 3:
                d.line((10, 2, 11, 5, 13, 5, 14, 7), fill="#758987")
            if course:
                d.rectangle((0, 11, 15, 13), fill="#618582")
                d.line((0, 11, 15, 11), fill="#8ba9a0")
                d.rectangle((0, 14, 15, 15), fill="#415e63")
            tiles.append((f"Стеновая плитка · {'низ' if course else 'верх'}, {label}", art))
    return tiles


def clinical_tileset():
    tiles = clinical_tiles()
    columns = 4
    width, height = columns*TILE, len(tiles)//columns*TILE
    atlas, _ = image((width, height))
    metadata = []
    for index, (name, art) in enumerate(tiles):
        atlas.paste(art, (index % columns*TILE, index // columns*TILE))
        metadata.append({"id": index, "properties": [{"name": "name", "type": "string", "value": name}]})
    return atlas, {
        "type": "tileset", "name": "Операционная", "tilewidth": TILE, "tileheight": TILE,
        "image": "terrain.png", "imagewidth": width, "imageheight": height,
        "columns": columns, "tilecount": len(tiles), "tiles": metadata,
    }
