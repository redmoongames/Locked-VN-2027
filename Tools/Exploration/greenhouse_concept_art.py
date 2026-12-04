"""Native 16 px materials and paired prop views for Mari's five greenhouse concepts."""

from dataclasses import dataclass
from random import Random

from PIL import Image, ImageDraw

from greenhouse_art import (
    BARK, CLAY, CLAY_LIGHT, COPPER, CREAM, FOG, GLASS, INK, IRON, LEAF,
    LEAF_DARK, LEAF_LIGHT, LOAM, ROSE, ROSE_LIGHT, SLATE, SOIL, WOOD,
    climate_gauge, gardener_bell, glaze_bed, grafted_rose, label_board, moth_box,
    planting_bed, pot, rain_cask, roof_vent, runoff_grate, seed_crates,
    wall_trellis,
)
from mari_wing_art import Furniture, FurnitureView, TILE, image


@dataclass(frozen=True)
class RoomTheme:
    title: str
    floor: tuple[str, str, str, str]
    wall: tuple[str, str, str, str]
    paving: str
    detail: str


THEMES = {
    "rose": RoomTheme("Розарий Мари", ("#49352f", "#3b2b2a", "#695042", "#302628"),
                      ("#42524b", "#586352", "#859072", "#303c37"), "wood", "Лепестки на досках"),
    "nursery": RoomTheme("Рассадник", ("#5f4840", "#4b3b38", "#866456", "#352e2e"),
                         ("#415654", "#58706a", "#8d9b84", "#354644"), "ceramic", "Земля на плитке"),
    "water": RoomTheme("Контур полива", ("#495c5e", "#3e5054", "#637778", "#303c43"),
                       ("#3e5b58", "#577670", "#83a195", "#2c4445"), "stone", "Мокрые плиты"),
    "night": RoomTheme("Ночная коллекция", ("#393746", "#2f2c3d", "#55566d", "#282835"),
                       ("#344c54", "#496471", "#77919b", "#283944"), "wood", "Лунный блик"),
    "storm": RoomTheme("После непогоды", ("#554039", "#44333a", "#795847", "#342c33"),
                       ("#45524d", "#626559", "#899084", "#34454a"), "wood", "Влажные доски и щепки"),
}


def floor_tile(theme, variant, detail=False):
    light, dark, edge, seam = theme.floor
    art, d = image((TILE, TILE))
    d.rectangle((0, 0, 15, 15), fill=light)
    rng = Random(21 + variant * 17)
    if theme.paving == "wood":
        for row in (0, 4, 8, 12):
            d.rectangle((0, row, 15, row + 2), fill=light if rng.randrange(3) else dark)
            d.line((0, row + 3, 15, row + 3), fill=seam)
            x = rng.randrange(2, 14)
            d.line((x, row, x, row + 2), fill=seam)
            lengths = (rng.randrange(2, 5), rng.randrange(5, 9))
            d.line((1, row, lengths[0], row), fill=edge)
            d.line((lengths[1] + 4, row + 1, 15, row + 1), fill=dark)
    else:
        span = 8 if theme.paving == "ceramic" else 16
        for y in range(0, TILE, span):
            for x in range(0, TILE, span):
                end_x, end_y = x + span - 1, y + span - 1
                shade = light if (x + y + variant) % 3 else dark
                d.rectangle((x, y, end_x, end_y), fill=shade, outline=seam)
                d.line((x + 1, y + 1, end_x - 1, y + 1), fill=edge)
                d.line((x + 1, end_y - 1, end_x - 1, end_y - 1), fill=dark)
        if theme.paving == "stone" and variant in (2, 3):
            d.line(((3, 12), (5, 9), (8, 9), (9, 6)), fill=dark)
    for _ in range(5):
        d.point((rng.randrange(2, 14), rng.randrange(2, 14)), fill=dark)
    if detail:
        if theme.paving == "ceramic":
            d.polygon(((2, 8), (6, 5), (9, 7), (13, 6), (14, 11), (7, 13), (3, 11)), fill=SOIL)
            d.point(((4, 8), (7, 8), (8, 10), (12, 9), (4, 12)), fill=LOAM)
        elif theme.paving == "stone" or theme.title == "После непогоды":
            d.polygon(((1, 10), (4, 7), (8, 7), (10, 4), (13, 5), (15, 9),
                       (12, 12), (8, 11), (4, 13)), fill="#415557", outline="#36474b")
            d.line((4, 10, 8, 9, 10, 9), fill=SLATE)
            d.point(((9, 10), (2, 12), (12, 7)), fill=FOG)
        elif theme.title == "Розарий Мари":
            for x, y in ((4, 6), (10, 4), (12, 10), (7, 12)):
                d.line((x, y, x + 1, y + 1), fill=ROSE)
                d.point((x, y), fill=ROSE_LIGHT)
        else:
            d.line(((2, 8), (6, 4), (8, 4), (4, 8)), fill="#62708a")
            d.line(((8, 13), (12, 9), (13, 9), (11, 11)), fill="#4a586d")
    return art


def wall_tile(theme, course, variant):
    base, shade, glint, trim = theme.wall
    art, d = image((TILE, TILE))
    d.rectangle((0, 0, 15, 15), fill=base)
    if course == 0:
        if theme.paving == "stone":
            for y in (0, 5, 10):
                d.line((0, y, 15, y), fill=trim)
                d.line((0, y + 1, 15, y + 1), fill=shade)
                d.line((4 + (y % 3) * 3, y, 4 + (y % 3) * 3, y + 4), fill=trim)
        else:
            for x in (0, 8):
                d.rectangle((x + 1, 0, x + 7, 14), fill=base if x else shade)
                d.line((x, 0, x, 14), fill=trim)
                d.line((x + 1, 0, x + 1, 14), fill=glint)
        if variant == 1:
            d.line((4, 12, 7, 8, 9, 8, 13, 4), fill=shade)
            d.line((8, 11, 12, 7), fill=glint)
        elif variant == 2:
            d.polygon(((3, 12), (7, 10), (8, 5), (12, 6), (10, 11), (12, 14), (3, 14)), fill=trim)
            d.line((5, 11, 7, 11, 8, 8), fill=shade)
        elif variant == 3:
            d.line((12, 1, 10, 5, 11, 8, 7, 13), fill=trim)
            d.line((11, 8, 14, 10), fill=shade)
        d.line((0, 15, 15, 15), fill=trim)
    else:
        for y in (0, 4, 8):
            d.rectangle((0, y, 15, y + 2), fill=base if y == 4 else shade)
            d.line((0, y + 3, 15, y + 3), fill=trim)
        d.line((0, 12, 15, 12), fill=glint)
        d.rectangle((0, 13, 15, 15), fill=trim)
        if variant == 1:
            d.line((2, 9, 6, 9, 7, 10), fill=base)
            d.point((11, 6), fill=glint)
        elif variant == 2:
            d.line((3, 11, 7, 8, 10, 10), fill=trim)
            d.point((9, 8), fill=glint)
        elif variant == 3:
            d.line((12, 4, 10, 8, 10, 11), fill=trim)
            d.point((5, 6), fill=glint)
    return art


def concept_tileset():
    """Each theme occupies 16 consecutive tiles in the shared atlas."""
    columns = 8
    stride = 16
    atlas, _ = image((columns*TILE, len(THEMES)*2*TILE))
    metadata = []
    for theme in THEMES.values():
        records = [(f"Пол · вариант {i+1}", floor_tile(theme, i)) for i in range(4)]
        records += [(f"Стена · верх, вариант {i+1}", wall_tile(theme, 0, i)) for i in range(4)]
        records += [(f"Стена · низ, вариант {i+1}", wall_tile(theme, 1, i)) for i in range(4)]
        cap, d = image((TILE, TILE))
        d.rectangle((0, 0, 15, 15), fill="#171c20")
        d.line((0, 0, 15, 0), fill=theme.wall[2])
        d.line((0, 14, 15, 14), fill=theme.wall[3])
        edge = cap.copy()
        ImageDraw.Draw(edge).line((14, 0, 14, 15), fill=theme.wall[1])
        threshold = floor_tile(theme, 0)
        d = ImageDraw.Draw(threshold)
        d.rectangle((0, 6, 15, 9), fill=theme.wall[3])
        d.line((0, 6, 15, 6), fill=theme.wall[2])
        records += [("Верх стены", cap), ("Боковая грань стены", edge),
                    ("Порог", threshold), (theme.detail, floor_tile(theme, 2, detail=True))]
        assert len(records) == stride
        for label, art in records:
            index = len(metadata)
            atlas.paste(art, (index % columns*TILE, index // columns*TILE))
            metadata.append({"id": index, "properties": [
                {"name": "name", "type": "string", "value": f"{theme.title} · {label}"},
            ]})
    return atlas, {
        "type": "tileset", "name": "Парник Мари · пять материалов", "tilewidth": TILE, "tileheight": TILE,
        "image": "terrain.png", "imagewidth": atlas.width, "imageheight": atlas.height,
        "columns": columns, "tilecount": len(metadata), "tiles": metadata,
    }


def plant_bed(art, view, kind, damaged=False):
    planting_bed(view, roses=kind in {"rose_bed", "rose_fern"}, wilted=damaged)
    if not damaged and kind in {"white_bed", "rose_fern", "herb_bed"}:
        for row, y in enumerate(range(8, view.depth - 5, 10)):
            for column, x in enumerate(range(8, view.width - 5, 10)):
                if kind == "rose_fern" and column % 2:
                    continue
                x += row % 2
                y += column % 2
                height = 13 if kind == "white_bed" else 11
                if kind == "white_bed":
                    view.oval((x-2, y-2, x+3, y+1), height, "#ccd6bf", IRON)
                    view.surface((x, y-1, x+1, y), height, "#e4deb5")
                else:
                    for side in (-1, 1):
                        view.polygon(((x, y+2), (x+4*side, y-3), (x+3*side, y+1), (x, y+4)),
                                     height, LEAF, LEAF_DARK)
                    view.surface((x, y-3, x+1, y+2), height, LEAF_LIGHT)
    if kind in {"covered_bed", "patched_bed"}:
        glaze_bed(art, view)
    if damaged and kind == "covered_bed":
        x, y = view.bounds((view.width//2, 9, view.width//2 + 1, 10), 22)[:2]
        dx = 1 if view.side else -1
        ImageDraw.Draw(art).line(
            ((x, y), (x+dx*4, y+5), (x+dx*3, y+9), (x+dx*7, y+13)),
            fill=CREAM,
        )
    if kind == "patched_bed":
        points = ((view.width-9, 4), (view.width-3, 4), (view.width-3, 16), (view.width-8, 16))
        view.polygon(points, 16, "#8da6a0", CREAM)
        view.surface((view.width-6, 6, view.width-5, 15), 16, "#b2beb1")


def workbench(view, repair=False):
    width, depth = view.width, view.depth
    for x in (2, width-6):
        for y in (2, depth-6):
            view.block((x, y, x+3, y+3), 0, 17, BARK, WOOD)
    view.block((3, 3, width-3, depth-3), 3, 6, BARK, WOOD)
    view.block((1, 1, width-1, depth-1), 14, 17, BARK, WOOD)
    view.surface((2, 2, width-2, 3), 17, COPPER)
    view.surface((5, 5, 16, depth-3), 17, LOAM, SOIL)
    view.surface((19, 6, 27, 11), 17, CREAM, SOIL)
    view.surface((20, 7, 25, 8), 17, BARK)
    for x, y, radius in ((width-11, 7, 5), (width-22, 7, 3)):
        pot(view, x, y, radius, 17, soil=False)
    if repair:
        view.polygon(((5, 2), (13, 3), (16, depth-3), (5, depth-2)), 18, "#989480", LOAM)
        view.surface((7, 5, 8, depth-3), 18, CLAY_LIGHT)
    else:
        view.surface((7, 6, 13, 8), 17, SLATE)
        view.surface((11, 6, 15, 7), 17, CREAM)


def seed_tray(view):
    w = view.width
    view.block((1, 2, w-1, 14), 0, 6, BARK, WOOD)
    for x in range(5, w-4, 7):
        for y in (5, 10):
            view.surface((x-2, y-2, x+3, y+3), 6, SOIL, LOAM)
            view.oval((x-2, y-2, x+2, y+2), 8, LEAF, LEAF_DARK)
            view.surface((x, y-1, x+2, y), 9, LEAF_LIGHT)


def cistern(view):
    w, d = view.width, view.depth
    view.block((1, 1, w-1, d-1), 0, 13, SLATE, IRON)
    view.surface((3, 3, w-3, d-3), 13, GLASS, INK)
    for y in range(6, d-4, 6):
        view.surface((7+(y % 3), y, w-7, y+1), 13, FOG)
    for x in (8, w-11):
        view.oval((x, 9, x+5, 12), 14, LEAF)
        view.surface((x+1, 9, x+4, 10), 14, LEAF_LIGHT)
    left, _, right, front = view.bounds((1, 1, w-1, d-1), 13)
    for x in range(left+4, right-2, 12):
        view.draw.line((x, front, x, front+9), fill=FOG)
    view.draw.line((left+1, front+2, right-1, front+2), fill=GLASS)
    view.block((w-7, d-6, w-4, d-2), 13, 17, COPPER, BARK)


def cabinet(view, large=False):
    w, d = view.width, view.depth
    cabinet_height = 30 if large else 29
    for x in (2, w-5):
        for y in (2, d-5):
            view.block((x, y, x+3, y+3), 0, 8, COPPER, IRON)
    view.block((1, 1, w-1, d-1), 6, cabinet_height, GLASS, IRON)
    view.surface((3, 3, w-3, d-3), cabinet_height, SLATE, FOG)
    left, _, right, front = view.bounds((1, 1, w-1, d-1), cabinet_height)
    view.draw.rectangle((left+2, front+2, right-2, front+21), fill=GLASS, outline=INK)
    for x in range(left+5, right-3, 9 if large else 6):
        for flip in (-1, 1):
            view.draw.line((x, front+19, x+3*flip, front+12, x+4*flip, front+7), fill=LEAF)
            view.draw.line((x, front+13, x+3*flip, front+10), fill=LEAF_LIGHT)
        view.draw.point((x+2, front+4), fill=FOG)
    for x in range(left+4, right-1, max(5, (right-left)//3)):
        view.draw.line((x, front, x, front+22), fill=COPPER)
    view.draw.line((left+1, front+22, right-1, front+22), fill=COPPER)
    for y in range(5, d-2, 7):
        view.surface((3, y, w-3, y+1), cabinet_height, FOG)


def cloche_stand(view):
    w, d = view.width, view.depth
    for x in (2, w-5):
        for y in (2, d-5):
            view.block((x, y, x+3, y+3), 0, 13, BARK, WOOD)
    view.block((1, 2, w-1, d-2), 9, 13, BARK, WOOD)
    for x in (8, w-8):
        left, top, right, bottom = view.bounds((x-5, 4, x+5, 10), 25)
        view.draw.rounded_rectangle((left, top, right, bottom+10), radius=3, fill=GLASS, outline=INK)
        view.draw.line((left+1, top+3, left+1, bottom+5), fill=FOG)
        center = (left+right)//2
        view.draw.line((center, bottom+6, center+1, top+5), fill=LEAF_LIGHT)
        view.draw.point((center+1, top+5), fill=CREAM)
        view.draw.line((left+1, bottom+9, right-1, bottom+9), fill=COPPER)


def lamp_stand(view):
    view.block((2, 2, 14, 14), 0, 7, BARK, WOOD)
    x, y, _, _ = view.bounds((8, 8, 9, 9), 7)
    mirror = -1 if view.side else 1
    view.draw.line((x, y, x-2*mirror, y-10, x+2*mirror, y-16), fill=COPPER, width=2)
    view.draw.ellipse((x-4+2*mirror, y-19, x+4+2*mirror, y-13), fill="#bd925c", outline=INK)
    view.draw.line((x-2+2*mirror, y-14, x+2+2*mirror, y-14), fill="#efd096")


def spare_boards(view):
    d = view.depth
    for i, x in enumerate((2, 5, 9)):
        view.block((x, 2+i, x+4, d-2-i), 0, 4+i*2, BARK, WOOD)
        view.surface((x, 3+i, x+1, d-3-i), 4+i*2, COPPER)
    view.surface((3, d//2, 12, d//2+2), 9, CREAM)
    view.surface((3, d//2+5, 12, d//2+6), 9, CREAM)


def wall_rail(width, packets=False):
    art, d = image((width, TILE))
    d.rectangle((2, 3, width-3, 6), fill=BARK, outline=INK)
    d.line((3, 3, width-4, 3), fill=COPPER)
    for i, x in enumerate(range(6, width-4, 9)):
        if packets:
            d.rectangle((x, 5-i % 2, x+4, 12), fill=CREAM if i % 2 else CLAY_LIGHT, outline=WOOD)
            d.point((x+2, 7), fill=LEAF)
        else:
            d.line((x, 5, x+1, 10, x-1, 13), fill=IRON, width=2)
            d.point((x, 7), fill=FOG)
    return art


def pipe_bank(width):
    art, d = image((width, 2*TILE))
    d.line((3, 10, width-7, 10, width-7, 24), fill=INK, width=6)
    d.line((3, 9, width-8, 9, width-8, 24), fill=COPPER, width=3)
    for x in range(10, width-6, 17):
        d.line((x, 11, x, 29), fill=IRON, width=4)
        d.line((x, 12, x, 27), fill=COPPER, width=2)
        d.ellipse((x-4, 8, x+4, 16), fill=CLAY, outline=INK)
        d.line((x-2, 11, x+2, 11), fill=CLAY_LIGHT)
    return art


def gutter():
    art, d = image((32, 32))
    d.polygon(((4, 4), (26, 4), (21, 12), (14, 14), (6, 12)), fill=SLATE, outline=INK)
    d.line((6, 8, 22, 8), fill=FOG)
    d.line((20, 12, 20, 21, 26, 21, 26, 28), fill=IRON, width=5)
    d.line((19, 12, 19, 20, 25, 20, 25, 27), fill=COPPER, width=2)
    d.point((26, 30), fill=FOG)
    return art


def hose_hook():
    art, d = image((32, 32))
    d.line((8, 8, 19, 8, 20, 11), fill=COPPER, width=2)
    for b in ((4, 10, 25, 25), (7, 13, 22, 23), (9, 15, 20, 21)):
        d.ellipse(b, outline=LEAF, width=2)
    d.line((20, 24, 25, 25, 27, 29), fill=LEAF, width=2)
    d.point((27, 29), fill=COPPER)
    return art


def patched_window():
    art = roof_vent(False)
    d = ImageDraw.Draw(art)
    d.line((25, 5, 20, 9, 19, 14, 15, 16, 11, 22), fill=CREAM)
    d.line((19, 14, 24, 16, 27, 20), fill=FOG)
    d.line((15, 16, 11, 14, 8, 15), fill=FOG)
    return art


def shade_blind(width):
    art, d = image((width, 32))
    d.rectangle((2, 3, width-3, 7), fill=COPPER, outline=INK)
    d.polygon(((5, 7), (width-6, 7), (width-6, 20), (width-10, 22), (6, 23)),
              fill="#827e6f", outline=WOOD)
    d.rectangle((width-18, 12, width-11, 18), fill=CLAY, outline=LOAM)
    d.point(((width-17, 13), (width-12, 13), (width-15, 17)), fill=CREAM)
    d.line((width-5, 7, width-5, 27), fill=COPPER)
    d.ellipse((width-7, 26, width-3, 30), outline=CREAM)
    return art


def trellis(leafy=True):
    art = Image.new("RGBA", (80, 32))
    leaf = wall_trellis(leafy)
    for x in (0, 24, 48):
        art.alpha_composite(leaf, (x, 0))
    return art


def amber_sconce():
    art, d = image((16, 32))
    d.line((4, 4, 10, 4, 11, 11), fill=COPPER, width=2)
    d.rectangle((5, 11, 12, 22), fill="#bd925c", outline=INK)
    d.rectangle((7, 13, 10, 19), fill="#e1ba7e")
    d.line((6, 21, 11, 21), fill=COPPER)
    d.point((8, 24), fill=FOG)
    return art


def specimen_shelf():
    art, d = image((32, 32))
    d.rectangle((1, 2, 30, 28), fill=WOOD, outline=INK)
    d.rectangle((3, 4, 28, 25), fill=GLASS, outline=IRON)
    for y in (6, 17):
        for x in (6, 14, 22):
            d.rounded_rectangle((x, y, x+4, y+7), radius=1, fill=SLATE, outline=INK)
            d.line((x+1, y+2, x+1, y+5), fill=FOG)
            d.point((x+2, y+4), fill=LEAF_LIGHT)
            d.line((x, y, x+3, y), fill=CREAM)
        d.line((3, y+8, 28, y+8), fill=COPPER)
    d.line((2, 3, 29, 3), fill=BARK)
    return art


def wall_side(height, projection, kind):
    """Narrow profile of the same fixture, with its mounting edge on the left."""
    art, d = image((TILE, height))
    top, bottom = 3, height - 4
    d.rectangle((2, top, 4, bottom), fill=IRON, outline=INK)
    end = 4 + projection
    if kind in {"pipe", "hose", "sconce", "gutter"}:
        mid = (top+bottom)//2
        d.line((4, mid-5, end, mid-5, end, mid+6), fill=INK, width=4)
        d.line((4, mid-6, end-1, mid-6, end-1, mid+4), fill=COPPER, width=2)
        fill = LEAF if kind == "hose" else "#e1ba7e" if kind == "sconce" else SLATE
        d.rectangle((max(5,end-3), mid-1, end+1, mid+5), fill=fill, outline=INK)
    else:
        tone = LEAF_DARK if kind == "trellis" else GLASS if kind in {"window","vent","moth"} else BARK
        d.polygon(((4, top), (end, top+2), (end, bottom-1), (4, bottom)), fill=tone, outline=INK)
        d.line((end, top+3, end, bottom-2), fill=COPPER if tone == BARK else FOG)
        if kind in {"shelf","tools","tags","trellis"}:
            d.line((4, bottom-3, end+1, bottom-3), fill=COPPER, width=2)
        if kind in {"blind","window","vent","moth","gauge"}:
            d.point((end-1, top+4), fill=CREAM)
    return art


def watering_can(view):
    view.oval((3, 5, 12, 14), 3, SLATE, INK)
    view.block((4, 6, 12, 13), 1, 10, SLATE, IRON)
    view.oval((4, 6, 12, 13), 10, FOG, INK)
    view.oval((6, 8, 10, 11), 10, GLASS)
    view.block((10, 4, 13, 7), 6, 9, SLATE, IRON)
    view.block((12, 2, 15, 5), 8, 10, FOG, SLATE)
    left, top, right, bottom = view.bounds((1, 6, 7, 13), 11)
    view.draw.arc((left, top, right, bottom+6), 80, 298, fill=COPPER, width=2)


def chipped_clay():
    art, d = image((32, 16))
    for points in (((3, 7), (8, 3), (13, 7), (8,11)),
                   ((13, 11), (20, 7), (21, 12), (16, 14)),
                   ((23, 3), (29, 4), (28, 8), (24, 9))):
        d.polygon(points, fill=CLAY, outline=WOOD)
        d.line(points[:2], fill=CLAY_LIGHT)
    d.point(((3, 11), (19, 3), (26, 12)), fill=LOAM)
    return art


# Local IDs are prefixed with the theme when written to the common catalog.
WALL_OBJECTS = {
    "rose": (
        ("trellis", "Широкая шпалера с розами", trellis, 7, "trellis"),
        ("sconce", "Янтарный фонарь", amber_sconce, 7, "sconce"),
        ("tags", "Доска с бирками роз", label_board, 4, "tags"),
    ),
    "nursery": (
        ("tools", "Рейка с садовыми инструментами", lambda: wall_rail(48), 6, "tools"),
        ("seeds", "Полка с пакетами семян", lambda: wall_rail(48, packets=True), 8, "shelf"),
        ("gauge", "Прибор учёта температуры и влажности", climate_gauge, 5, "gauge"),
    ),
    "water": (
        ("pipe", "Труба с тремя вентилями", lambda: pipe_bank(64), 8, "pipe"),
        ("gutter", "Жёлоб конденсата с отводом", gutter, 9, "gutter"),
        ("hose", "Шланг на настенном крюке", hose_hook, 8, "hose"),
    ),
    "night": (
        ("vent", "Лунная фрамуга", lambda: roof_vent(True), 6, "vent"),
        ("specimens", "Полка с пробирками и бирками", specimen_shelf, 8, "shelf"),
        ("moth", "Рамка с ночной бабочкой", moth_box, 4, "moth"),
    ),
    "storm": (
        ("window", "Треснувшая фрамуга", patched_window, 5, "window"),
        ("blind", "Заплатанная свёрнутая штора", lambda: shade_blind(48), 7, "blind"),
        ("bell", "Колокольчик у притвора", gardener_bell, 6, "sconce"),
    ),
}


FLOOR_OBJECTS = {
    "rose": (
        ("long_bed", "Длинная грядка с розами", (2, 4), 16, "rose_bed"),
        ("mixed_bed", "Грядка с розами и папоротником", (3, 3), 16, "rose_fern"),
        ("standard", "Роза на штамбе", (1, 1), 48, "grafted_rose"),
        ("table", "Консоль для обрезки роз", (3, 1), 32, "workbench"),
        ("cabinet", "Витрина с отдельным кустом", (1, 1), 32, "cabinet"),
    ),
    "nursery": (
        ("bench", "Длинный стол для пересадки", (4, 1), 32, "workbench"),
        ("tray", "Лоток с ячейками рассады", (2, 1), 16, "seed_tray"),
        ("bed", "Открытая грядка с рассадой", (2, 2), 16, "seed_bed"),
        ("cold_frame", "Стеклянный мини-парник", (2, 3), 32, "covered_bed"),
        ("long_frame", "Длинный стеклянный мини-парник", (2, 4), 32, "covered_bed"),
        ("crates", "Подписанные ящики для рассады", (2, 1), 16, "seed_crates"),
    ),
    "water": (
        ("small_bed", "Грядка мелиссы и садовых трав", (2, 3), 16, "herb_bed"),
        ("long_bed", "Длинная грядка трав", (2, 4), 16, "herb_bed"),
        ("barrel", "Бочка для дождевой воды", (1, 1), 32, "rain_cask"),
        ("cistern", "Стеклянный резервуар для полива", (3, 2), 32, "cistern"),
        ("can", "Лейка", (1, 1), 16, "watering_can"),
    ),
    "night": (
        ("bed", "Грядка белых ночных цветов", (2, 3), 16, "white_bed"),
        ("case", "Большая витрина с папоротником", (3, 3), 32, "large_cabinet"),
        ("cloches", "Столик с двумя колпаками", (2, 1), 32, "cloche_stand"),
        ("lamp", "Столик с лампой для осмотра", (1, 1), 32, "lamp_stand"),
        ("specimen", "Высокий стеклянный колпак", (1, 1), 32, "cabinet"),
    ),
    "storm": (
        ("roses", "Сохранённая грядка роз", (2, 3), 16, "rose_bed"),
        ("herbs", "Сохранённая грядка трав", (2, 3), 16, "herb_bed"),
        ("frame", "Парник с заменённой вставкой", (2, 4), 32, "patched_bed"),
        ("bench", "Рабочий стол с тканью и горшками", (3, 1), 32, "repair_bench"),
        ("boards", "Запасные доски для ремонта", (1, 2), 16, "spare_boards"),
    ),
}


def prop_id(theme, key):
    return f"greenhouse_concept_{theme}_{key}"


def wall_views(front, projection, kind):
    art = front()
    return {
        "front": (art, (art.width//TILE, art.height//TILE)),
        "side": (wall_side(art.height, projection, kind), (1, art.height//TILE)),
    }


def weathered(art):
    """Keep the original footprint and put wear inside the painted silhouette."""
    paint = Image.new("RGBA", art.size)
    pixels = paint.load()
    rng = Random(31 + art.width * 3 + art.height)
    for y in range(art.height):
        for x in range(art.width):
            r, g, b, alpha = art.getpixel((x, y))
            if not alpha:
                continue
            dust = rng.randrange(9) - 4
            tone = (r * 3 + g * 6 + b) // 10
            pixels[x, y] = (max(0, (r + tone) * 2 // 5 + dust),
                            max(0, (g + tone) * 3 // 8 + dust),
                            max(0, (b + tone) // 3 + dust), alpha)
    draw = ImageDraw.Draw(paint)
    for x0 in range(4, art.width - 3, 12):
        y0 = art.height // 3 + rng.randrange(-3, 4)
        for dx, dy in ((0, 0), (1, 1), (2, 1), (3, 2)):
            x, y = x0 + dx, y0 + dy
            if art.getpixel((x, y))[3] == 255:
                draw.point((x, y), fill="#896953" if dx % 2 else "#413332")
    return paint


def object_views(name, footing, rise, recipe, damaged_views=False):
    painters = {
        "grafted_rose": grafted_rose, "workbench": workbench,
        "repair_bench": lambda view: workbench(view, repair=True),
        "cabinet": cabinet, "large_cabinet": lambda view: cabinet(view, large=True),
        "seed_tray": seed_tray, "seed_crates": seed_crates, "rain_cask": rain_cask,
        "cistern": cistern, "watering_can": watering_can, "cloche_stand": cloche_stand,
        "lamp_stand": lamp_stand, "spare_boards": spare_boards,
    }
    spec = Furniture(name, *footing, rise)
    views = {}
    for facing, side in (("front", False), ("side", True)):
        columns, rows = spec.floor(side)
        art, paint = image((columns*TILE, rows*TILE + rise))
        view = FurnitureView(paint, spec, side)
        if recipe.endswith("bed") or recipe == "rose_fern":
            plant_bed(art, view, recipe)
        else:
            painters[recipe](view)
        views[facing] = art, (columns, rows)
        if damaged_views:
            damaged = art
            if recipe.endswith("bed") or recipe == "rose_fern":
                damaged, paint = image(art.size)
                plant_bed(damaged, FurnitureView(paint, spec, side), recipe, damaged=True)
            damaged = weathered(damaged)
            if recipe in {"cabinet", "cistern"}:
                x, y = columns*TILE//2, rows*TILE + rise - (26 if recipe == "cabinet" else 10)
                ImageDraw.Draw(damaged).line(
                    ((x-3, y-4), (x, y), (x-1, y+3), (x+3, y+7)), fill="#b5ac8e",
                )
            views[f"{facing}_damaged"] = damaged, (columns, rows)
    return views


def concept_props():
    objects, walls, decals = {}, {}, {}
    repairable_objects = {
        "rose": {"mixed_bed"},
        "nursery": {"bed", "long_frame", "bench"},
        "water": {"small_bed", "barrel", "cistern", "can"},
        "night": {"specimen"},
    }
    repairable_walls = {
        "rose": {"trellis", "sconce", "tags"},
        "night": {"vent"},
        "nursery": {"gauge"},
        "water": {"pipe"},
    }
    for theme in THEMES:
        for key, name, footing, rise, recipe in FLOOR_OBJECTS[theme]:
            objects[prop_id(theme, key)] = (
                name, object_views(name, footing, rise, recipe, key in repairable_objects.get(theme, ())),
            )
        for key, name, front, projection, kind in WALL_OBJECTS[theme]:
            views = wall_views(front, projection, kind)
            if key in repairable_walls.get(theme, ()):
                for facing, (art, footprint) in list(views.items()):
                    damaged = weathered(art)
                    if facing == "front" and key == "vent":
                        damaged = weathered(patched_window())
                    if facing == "front" and key == "trellis":
                        damaged = weathered(trellis(leafy=False))
                    if facing == "front" and key == "sconce":
                        ImageDraw.Draw(damaged).rectangle((7, 13, 10, 19), fill="#342e32")
                    views[f"{facing}_damaged"] = damaged, footprint
            walls[prop_id(theme, key)] = name, views
    grate, paint = image((TILE, TILE))
    runoff_grate(paint)
    for theme, key, name, front in (
        ("water", "drain", "Решётка для стока воды", grate),
        ("storm", "shards", "Керамические осколки", chipped_clay()),
    ):
        side = front.transpose(Image.Transpose.ROTATE_270)
        decals[prop_id(theme, key)] = (name, {
            "front": (front, (front.width//TILE, front.height//TILE)),
            "side": (side, (side.width//TILE, side.height//TILE)),
        })
        if key == "drain":
            clogged = weathered(front)
            ImageDraw.Draw(clogged).polygon(((5, 6), (9, 4), (12, 8), (9, 11), (4, 10)),
                                            fill=LOAM, outline=BARK)
            decals[prop_id(theme, key)][1].update(
                front_damaged=(clogged, (1, 1)),
                side_damaged=(clogged.transpose(Image.Transpose.ROTATE_270), (1, 1)),
            )
    return {"objects": objects, "floor_objects": decals, "wall_objects": walls}
