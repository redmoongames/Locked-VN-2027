"""Native 16 px pixel art for the medical-wing prop catalog."""

from dataclasses import dataclass
from typing import Callable

from mari_wing_art import Furniture, FurnitureView, TILE, image
from operating_room_art import AMBER, ENAMEL, GLASS, GREEN, INK, MINT, RED, STEEL, STEEL_DARK, STEEL_LIGHT

SHADOW = "#232b34"
TEAL = "#41615e"
LIT_GLASS = "#739895"
IVORY = "#d9d4b8"
LINEN = "#c2c1a8"
FOLD = "#898e7b"
WOOD_DARK = "#483a36"
WOOD = "#69513e"
WOOD_LIGHT = "#947957"
BRASS = "#ad8e61"
OLIVE = "#566152"
OLIVE_LIGHT = "#7e8767"


def box(d, bounds, fill, highlight=STEEL_LIGHT, edge=INK):
    d.rectangle(bounds, fill=fill, outline=edge)
    x, y, right, bottom = bounds
    if right - x > 2 and bottom - y > 2:
        d.line((x + 1, y + 1, right - 1, y + 1), fill=highlight)
        d.line((x + 1, y + 2, x + 1, bottom - 1), fill=highlight)


def fasteners(d, bounds):
    x, y, right, bottom = bounds
    d.point([(x, y), (right, y), (x, bottom), (right, bottom)], fill=STEEL_LIGHT)


def gauge(d, x, y, radius):
    d.ellipse((x-radius, y-radius, x+radius, y+radius), fill=LINEN, outline=INK)
    d.line((x, y, x + radius - 1, y - radius + 1), fill=STEEL_DARK)
    d.point((x, y), fill=INK)


def drawer(d, bounds, face, rim, pull):
    box(d, bounds, face, rim)
    x, y, right, bottom = bounds
    center = (x + right) // 2
    middle = (y + bottom) // 2
    d.line((center - 2, middle, center + 2, middle), fill=pull)
    d.line((center - 2, middle + 1, center + 2, middle + 1), fill=SHADOW)


def legs(view, width, depth, height, wheels=False):
    for x, y in ((3, 3), (width-6, 3), (3, depth-6), (width-6, depth-6)):
        view.block((x, y, x+3, y+3), 2 if wheels else 0, height, STEEL_LIGHT, STEEL_DARK)
        if wheels:
            view.oval((x-1, y-1, x+4, y+4), 1, SHADOW, INK)


def steel_stool(v):
    legs(v, 16, 16, 11)
    v.block((3, 3, 13, 13), 4, 6, STEEL_DARK, SHADOW)
    v.oval((1, 1, 15, 15), 13, INK)
    v.oval((2, 2, 14, 14), 14, GREEN, INK)
    v.oval((4, 3, 11, 6), 14, MINT)


def pedal_bin(v):
    v.oval((3, 2, 13, 13), 0, SHADOW)
    v.block((3, 2, 13, 13), 1, 13, STEEL_LIGHT, STEEL)
    left, _, right, front = v.bounds((3, 2, 13, 13), 13)
    v.draw.line((left+2, front+3, left+2, front+10), fill=STEEL_LIGHT)
    v.draw.line((right-2, front+3, right-2, front+10), fill=STEEL_DARK)
    v.oval((2, 1, 14, 14), 15, ENAMEL, INK)
    v.surface((5, 12, 11, 15), 0, STEEL_LIGHT, INK)
    v.surface((6, 4, 10, 5), 15, RED)


def bedside_table(v):
    legs(v, 16, 16, 7)
    v.block((1, 2, 15, 14), 3, 13, WOOD_LIGHT, WOOD_DARK)
    x, _, right, front = v.bounds((1, 2, 15, 14), 13)
    drawer(v.draw, (x+1, front+1, right-1, front+7), WOOD, WOOD_LIGHT, BRASS)
    v.oval((8, 3, 13, 8), 13, STEEL_DARK)
    v.block((8, 3, 12, 7), 13, 18, ENAMEL, STEEL_LIGHT)
    v.surface((3, 4, 7, 9), 13, LINEN, WOOD_DARK)


def locker(v):
    d = v.draw
    v.block((1, 10, 15, 28), 1, 37, OLIVE_LIGHT, OLIVE)
    x, top, right, front = v.bounds((1, 10, 15, 28), 37)
    d.line((x+1, top+1, right-1, top+1), fill=FOLD)
    d.rectangle((x+2, top+3, right-2, front-2), outline=OLIVE)
    d.line((x+3, top+5, x+3, front-4), fill=FOLD)
    box(d, (x+1, front+1, right-1, front+33), TEAL, OLIVE_LIGHT)
    for y in (front+5, front+8, front+26, front+29):
        d.line((x+4, y, right-3, y), fill=INK)
    d.rectangle((right-4, front+14, right-3, front+19), fill=BRASS)
    d.point((x+3, front+13), fill=RED)


def linen_hamper(v):
    legs(v, 16, 32, 9, wheels=True)
    v.block((2, 3, 14, 28), 5, 22, STEEL_LIGHT, FOLD)
    v.surface((3, 4, 13, 27), 22, SHADOW, STEEL_LIGHT)
    v.polygon(((4, 7), (10, 5), (12, 11), (11, 21), (13, 24), (10, 26),
               (3, 24), (3, 15)), 22, LINEN, FOLD)
    v.polygon(((5, 10), (9, 8), (9, 16), (11, 19), (7, 20), (5, 16)), 22, IVORY)
    x, _, right, front = v.bounds((2, 3, 14, 28), 22)
    v.draw.line((x+3, front+5, x+4, front+13, right-4, front+14, right-2, front+5), fill=LINEN)
    v.draw.line((x+1, front, right-1, front), fill=STEEL_LIGHT)


def entry_mat():
    art, d = image((16, 32))
    box(d, (1, 1, 14, 30), TEAL, OLIVE_LIGHT)
    for y in range(4, 28, 4):
        d.line((3, y, 12, y), fill=OLIVE_LIGHT if y % 8 == 0 else INK)
    d.line((3, 28, 12, 28), fill=FOLD)
    return art


def anesthesia_machine(v):
    d = v.draw
    legs(v, 32, 32, 5, wheels=True)
    v.block((5, 6, 30, 27), 4, 25, STEEL_LIGHT, STEEL)
    left, _, right, front = v.bounds((5, 6, 30, 27), 25)
    box(d, (left+2, front+2, right-2, front+12), GLASS)
    gauge(d, left+7, front+7, 4)
    d.rectangle((left+13, front+5, right-4, front+9), fill=SHADOW)
    d.line((left+14, front+7, left+16, front+7, left+18, front+6, right-5, front+8), fill=MINT)
    for y in (front+16, front+18):
        d.line((left+9, y, right-4, y), fill=INK)
    for x in (11, 20):
        v.block((x, 7, x+6, 15), 25, 38, MINT, GLASS)
        l, t, r, b = v.bounds((x, 7, x+6, 15), 38)
        d.line((l+2, b+2, l+2, b+10), fill=LIT_GLASS)
        v.surface((x+1, 9, x+5, 13), 40, STEEL, INK)
    hose = ((left+3, front-13), (left-2, front-8), (1, front+10), (2, front+15),
            (left+2, front+16), (left+5, front+13))
    d.line(hose, fill=INK, width=3)
    d.line(hose, fill=GREEN)


def sterilizer(v):
    d = v.draw
    legs(v, 32, 32, 8)
    v.block((2, 4, 30, 29), 4, 19, STEEL, STEEL_DARK)
    v.block((3, 3, 29, 28), 19, 34, ENAMEL, STEEL)
    x, top, right, front = v.bounds((3, 3, 29, 28), 34)
    d.line((x+2, top+2, right-3, top+2), fill=IVORY)
    d.rectangle((x+3, top+4, right-3, front-3), outline=STEEL_LIGHT)
    for y in range(top+7, top+15, 2):
        d.line((x+6, y, x+13, y), fill=STEEL)
    d.ellipse((x+4, front-1, x+20, front+14), fill=STEEL_LIGHT, outline=INK)
    d.ellipse((x+6, front+1, x+18, front+12), fill=TEAL, outline=STEEL_DARK)
    d.line((x+12, front+5, x+20, front+5), fill=ENAMEL, width=2)
    d.point((right-2, front+4), fill=AMBER)
    drawer(d, (x+5, front+17, right-4, front+25), STEEL_DARK, STEEL, STEEL_LIGHT)


def wheelchair(v):
    d = v.draw
    for x in (1, 25):
        _, _, _, front = v.bounds((x, 10, x+6, 25), 0)
        d.ellipse((x, front-23, x+5, front-1), fill=SHADOW, outline=INK)
        d.line((x+2, front-20, x+2, front-5), fill=STEEL)
        d.point((x+3, front-12), fill=ENAMEL)
    v.oval((5, 24, 10, 30), 1, INK)
    v.oval((22, 24, 27, 30), 1, INK)
    v.block((6, 4, 26, 9), 8, 29, STEEL_LIGHT, STEEL_DARK)
    v.block((8, 5, 24, 10), 13, 26, GREEN, TEAL)
    v.block((7, 9, 25, 22), 10, 15, TEAL, STEEL_DARK)
    for x in (5, 24):
        v.block((x, 9, x+3, 22), 8, 20, STEEL_LIGHT, STEEL_DARK)
    v.block((9, 23, 23, 29), 0, 3, STEEL, STEEL_DARK)


def recovery_bed(v):
    legs(v, 32, 48, 9)
    v.block((3, 3, 29, 45), 5, 12, STEEL_LIGHT, STEEL_DARK)
    v.block((4, 4, 28, 44), 12, 17, LINEN, FOLD)
    v.block((3, 3, 29, 6), 20, 23, STEEL_LIGHT, STEEL)
    v.block((4, 3, 6, 6), 11, 22, STEEL_LIGHT, STEEL)
    v.block((26, 3, 28, 6), 11, 22, STEEL_LIGHT, STEEL)
    v.polygon(((7, 6), (24, 6), (26, 8), (26, 14), (23, 16), (8, 15), (6, 13), (6, 8)), 19, IVORY, FOLD)
    v.polygon(((5, 17), (26, 16), (28, 21), (27, 41), (5, 43), (4, 29)), 17, GREEN, TEAL)
    v.surface((5, 18, 27, 21), 17, MINT)
    v.polygon(((6, 24), (10, 22), (9, 33), (13, 37), (8, 41)), 17, TEAL)
    v.polygon(((21, 24), (24, 23), (25, 31), (22, 36), (22, 30)), 17, "#749485")
    v.block((3, 42, 29, 45), 10, 20, STEEL_LIGHT, STEEL_DARK)
    x, _, right, front = v.bounds((3, 42, 29, 45), 20)
    v.draw.line((x+2, front+8, right-2, front+8), fill=STEEL)
    for col in range(x+4, right-1, 5):
        v.draw.line((col, front+2, col, front+7), fill=STEEL_LIGHT)


def transport_gurney(v):
    legs(v, 32, 48, 15, wheels=True)
    v.block((4, 6, 28, 41), 4, 8, STEEL, STEEL_DARK)
    v.block((3, 3, 29, 44), 12, 17, STEEL_LIGHT, STEEL_DARK)
    v.block((6, 6, 26, 42), 16, 20, TEAL, GLASS)
    for bounds in ((7, 7, 25, 18), (7, 19, 25, 29), (7, 30, 25, 41)):
        v.surface(bounds, 20, GREEN, TEAL)
    for x in (3, 27):
        v.block((x, 10, x+2, 35), 16, 24, STEEL_LIGHT, STEEL)
    v.block((9, 43, 23, 46), 15, 21, ENAMEL, STEEL)


def privacy_bay(v):
    d = v.draw
    for x, y in ((3, 42), (28, 42), (3, 6), (28, 6)):
        v.block((x-2, y-1, x+3, y+2), 0, 2, STEEL, SHADOW)
        v.block((x, y, x+2, y+2), 2, 34, STEEL_LIGHT, STEEL_DARK)
    for x, back, end in ((3, 7, 43), (25, 7, 43)):
        path = ((x, back), (x+5, back), (x+5, end), (x, end))
        top = [v.bounds((px, y, px+1, y+1), 32)[:2] for px, y in path]
        lower = [(col, row+25) for col, row in top]
        d.polygon((top[0], top[2], lower[2], lower[0]), fill=GREEN, outline=INK)
        d.line((top[0], top[2]), fill=MINT)
        for y in range(top[0][1]+5, top[2][1], 6):
            d.line((x+1, y+2, x+4, y+4), fill=TEAL)
    v.block((3, 6, 30, 9), 30, 34, STEEL_LIGHT, STEEL_DARK)
    v.block((5, 7, 28, 10), 9, 31, MINT, GREEN)
    x, _, right, front = v.bounds((5, 7, 28, 10), 31)
    for col in range(x+3, right-1, 4):
        d.line((col, front+1, col, front+20), fill=TEAL)


def intake_desk(v):
    d = v.draw
    v.block((2, 8, 46, 45), 1, 17, WOOD, WOOD_DARK)
    v.block((1, 7, 47, 45), 16, 20, WOOD_LIGHT, WOOD)
    x, top, right, front = v.bounds((1, 7, 47, 45), 20)
    for col in (x+3, x+19, x+35):
        box(d, (col, front+3, col+9, front+16), WOOD, "#80664e")
    d.line((x+2, top+2, right-2, top+2), fill=BRASS)
    v.surface((16, 23, 32, 36), 20, LINEN, WOOD_DARK)
    v.surface((23, 24, 24, 35), 20, WOOD)
    for y in (27, 29, 31, 33):
        v.surface((17, y, 22, y+1), 20, FOLD)
        v.surface((25, y, 30, y+1), 20, FOLD)
    v.oval((7, 12, 14, 20), 20, BRASS, WOOD_DARK)
    v.block((9, 14, 12, 16), 20, 32, BRASS, WOOD_DARK)
    v.oval((6, 13, 15, 19), 35, AMBER, WOOD_DARK)
    v.block((34, 11, 43, 19), 20, 27, LINEN, WOOD)
    for col in (36, 39, 42):
        v.surface((col, 12, col+1, 18), 27, FOLD)


def linen_station(v):
    legs(v, 48, 48, 9)
    d = v.draw
    v.block((3, 4, 45, 44), 2, 15, STEEL, TEAL)
    v.block((3, 3, 45, 21), 5, 35, OLIVE_LIGHT, OLIVE)
    x, _, right, front = v.bounds((3, 3, 45, 21), 35)
    box(d, (x+2, front+2, right-2, front+24), GLASS)
    for y in (front+9, front+16, front+23):
        d.line((x+3, y, right-3, y), fill=STEEL_LIGHT)
        for col in (x+5, x+15, x+26):
            d.rectangle((col, y-4, col+7, y-1), fill=LINEN, outline=FOLD)
    v.block((1, 23, 47, 46), 14, 18, MINT, STEEL)
    for x, y in ((6, 26), (24, 32), (33, 25)):
        v.block((x, y, x+10, y+8), 18, 22, LINEN, FOLD)
        v.surface((x+1, y+1, x+9, y+2), 22, IVORY)


def wash_island(v):
    legs(v, 48, 48, 9)
    d = v.draw
    v.block((2, 6, 46, 46), 5, 17, STEEL_LIGHT, STEEL)
    v.block((1, 4, 47, 45), 16, 21, ENAMEL, STEEL)
    v.surface((3, 6, 45, 43), 21, "#b2beb4", STEEL_LIGHT)
    v.surface((4, 7, 44, 8), 21, IVORY)
    for x in (5, 26):
        v.oval((x, 16, x+17, 39), 21, STEEL, GLASS)
        v.oval((x+2, 19, x+15, 36), 21, LIT_GLASS)
        v.oval((x+6, 27, x+10, 32), 21, GLASS)
        v.block((x+7, 10, x+9, 14), 21, 28, STEEL_LIGHT, STEEL_DARK)
        v.block((x+7, 13, x+9, 22), 27, 29, ENAMEL, STEEL)
    x, _, right, front = v.bounds((2, 6, 46, 46), 16)
    d.line((x+3, front+3, right-3, front+3), fill=STEEL_DARK)


def cage_sconce(d):
    d.rectangle((5, 0, 10, 6), fill=STEEL_DARK, outline=INK)
    d.ellipse((2, 3, 13, 14), fill=INK)
    d.ellipse((4, 5, 11, 12), fill=AMBER, outline=BRASS)
    d.line((6, 6, 6, 11), fill=IVORY)
    d.line((9, 5, 9, 12), fill=WOOD)
    d.line((3, 9, 12, 9), fill=WOOD)


def glove_dispenser(d):
    box(d, (1, 2, 14, 14), STEEL, STEEL_LIGHT)
    d.polygon(((5, 11), (4, 7), (5, 7), (6, 8), (6, 4), (7, 4), (7, 7),
               (8, 4), (9, 4), (9, 7), (10, 5), (11, 5), (10, 10), (9, 11)), fill=LINEN)
    d.line((3, 12, 12, 12), fill=INK)


def call_button(d):
    box(d, (3, 1, 12, 14), ENAMEL)
    d.rectangle((5, 4, 10, 10), fill=WOOD_DARK, outline=INK)
    d.rectangle((6, 5, 9, 8), fill=RED)
    d.point((7, 6), fill=AMBER)
    d.point((7, 12), fill=STEEL_DARK)


def observation_window(d):
    box(d, (1, 3, 30, 28), STEEL_DARK)
    box(d, (4, 6, 27, 24), GLASS, GREEN)
    d.polygon(((6, 19), (18, 8), (21, 8), (6, 22)), fill=LIT_GLASS)
    d.line((13, 22, 26, 11), fill=GREEN)
    d.line((15, 7, 15, 23), fill=STEEL_DARK, width=2)
    d.line((5, 23, 26, 23), fill=MINT)
    fasteners(d, (3, 5, 28, 26))


def procedure_clock(d):
    d.rectangle((12, 1, 19, 6), fill=STEEL, outline=INK)
    d.ellipse((3, 4, 28, 29), fill=STEEL, outline=INK)
    d.ellipse((6, 7, 25, 26), fill=LINEN, outline=STEEL_DARK)
    d.point(((15, 9), (15, 24), (8, 16), (23, 16)), fill=STEEL_DARK)
    d.line((15, 11, 15, 17, 21, 19), fill=INK)
    d.line((12, 21, 15, 17, 17, 15), fill=RED)
    d.point((15, 17), fill=AMBER)


def dressing_shelf(d):
    box(d, (2, 3, 29, 27), OLIVE, OLIVE_LIGHT)
    for y in (13, 24):
        d.rectangle((4, y-8, 27, y-1), fill=SHADOW)
        d.line((4, y, 27, y), fill=OLIVE_LIGHT)
    for x in (6, 12, 22):
        d.rectangle((x, 7, x+3, 12), fill=MINT, outline=TEAL)
        d.line((x+1, 9, x+2, 9), fill=IVORY)
    for y in (17, 20):
        box(d, (7, y, 23, y+3), FOLD, LINEN)


def wall_medicine_cabinet(d):
    box(d, (1, 2, 30, 45), STEEL, ENAMEL)
    box(d, (4, 5, 27, 32), GLASS, GREEN)
    for y in (17, 29):
        d.line((6, y, 25, y), fill=STEEL_LIGHT)
        for x in (7, 12, 19, 23):
            d.rectangle((x, y-5-(x % 3), x+2, y-1), fill=MINT)
            d.point((x+1, y-3), fill=LINEN)
    d.line((15, 5, 15, 32), fill=STEEL, width=2)
    d.point(((13, 20), (18, 20)), fill=IVORY)
    drawer(d, (4, 34, 27, 41), STEEL_DARK, STEEL_LIGHT, ENAMEL)
    fasteners(d, (3, 4, 28, 43))


def folded_stretcher(d):
    for y in (9, 33):
        box(d, (3, y, 28, y+4), STEEL, STEEL_LIGHT)
    box(d, (6, 3, 25, 43), WOOD, WOOD_LIGHT)
    box(d, (8, 7, 23, 39), TEAL, GREEN)
    d.line((10, 8, 10, 37), fill=MINT)
    d.line((20, 10, 20, 36), fill=GREEN)
    for y in (15, 30):
        d.rectangle((7, y, 24, y+2), fill=WOOD_DARK)
        box(d, (14, y-1, 18, y+3), BRASS, AMBER)
    d.line((11, 3, 11, 1, 20, 1, 20, 3), fill=STEEL_LIGHT)
    d.line((11, 43, 11, 46, 20, 46, 20, 43), fill=STEEL_LIGHT)


def exhaust_unit(d):
    box(d, (11, 0, 20, 13), STEEL, STEEL_LIGHT)
    box(d, (2, 10, 29, 44), STEEL_DARK)
    d.ellipse((5, 13, 26, 34), fill=SHADOW, outline=STEEL_LIGHT)
    for path in (((15, 23), (16, 15), (22, 17), (19, 21)),
                 ((16, 24), (23, 25), (22, 30), (17, 29)),
                 ((15, 24), (13, 31), (8, 27), (10, 23))):
        d.polygon(path, fill=STEEL)
    d.ellipse((13, 21, 18, 26), fill=GREEN, outline=INK)
    d.line((6, 39, 17, 39), fill=INK, width=2)
    d.point((23, 39), fill=AMBER)
    fasteners(d, (4, 12, 27, 42))


@dataclass(frozen=True)
class Prop:
    id: str
    name: str
    category: str
    width: int
    depth: int
    rise: int
    draw: Callable

    def sprite(self):
        size = (self.width*TILE, self.depth*TILE + self.rise)
        if self.category == "floor_objects":
            return self.draw()
        art, draw = image(size)
        if self.category == "wall_objects":
            self.draw(draw)
        else:
            spec = Furniture(self.name, self.width, self.depth, self.rise)
            self.draw(FurnitureView(draw, spec, side=False))
        return art

    @property
    def facing(self):
        return f"{self.width}x{self.depth}" if self.category == "wall_objects" else "front"


def furniture(draw, name, width, depth, rise):
    return Prop(f"med_{draw.__name__}", name, "objects", width, depth, rise, draw)


def wall(draw, name, width, height):
    return Prop(f"med_{draw.__name__}", name, "wall_objects", width, height, 0, draw)


PROPS = (
    furniture(steel_stool, "Стальной табурет", 1, 1, 15),
    furniture(pedal_bin, "Урна с педалью", 1, 1, 16),
    furniture(bedside_table, "Прикроватная тумба", 1, 1, 19),
    furniture(locker, "Узкий санитарный шкаф", 1, 2, 39),
    furniture(linen_hamper, "Тележка для белья", 1, 2, 24),
    Prop("med_entry_mat", "Решётчатый коврик", "floor_objects", 1, 2, 0, entry_mat),
    furniture(anesthesia_machine, "Наркозный аппарат", 2, 2, 42),
    furniture(sterilizer, "Стерилизатор", 2, 2, 37),
    furniture(wheelchair, "Кресло-каталка", 2, 2, 31),
    furniture(recovery_bed, "Палатная койка", 2, 3, 32),
    furniture(transport_gurney, "Транспортная каталка", 2, 3, 25),
    furniture(privacy_bay, "П-образная ширма", 2, 3, 36),
    furniture(intake_desk, "Стойка регистрации", 3, 3, 37),
    furniture(linen_station, "Станция чистого белья", 3, 3, 39),
    furniture(wash_island, "Двойная моечная станция", 3, 3, 32),
    wall(cage_sconce, "Бра в защитной решётке", 1, 1),
    wall(glove_dispenser, "Диспенсер перчаток", 1, 1),
    wall(call_button, "Кнопка вызова", 1, 1),
    wall(observation_window, "Смотровое стекло", 2, 2),
    wall(procedure_clock, "Процедурные часы", 2, 2),
    wall(dressing_shelf, "Полка с перевязочными", 2, 2),
    wall(wall_medicine_cabinet, "Настенная аптечка", 2, 3),
    wall(folded_stretcher, "Сложенные носилки", 2, 3),
    wall(exhaust_unit, "Блок вытяжки", 2, 3),
)


def preop_locker(v):
    plan = (1, 3, 15, 15)
    v.block(plan, 0, 40, OLIVE_LIGHT, OLIVE)
    x, top, right, front = v.bounds(plan, 40)
    v.draw.line((x+1, top+1, right-1, top+1), fill=FOLD)
    box(v.draw, (x+1, front+1, right-1, front+37), OLIVE, OLIVE_LIGHT)
    for y in (front+5, front+8, front+11, front+29, front+32):
        v.draw.line((x+4, y, right-3, y), fill=INK)
        v.draw.line((x+4, y-1, right-3, y-1), fill=OLIVE_LIGHT)
    v.draw.rectangle((x+3, front+17, x+5, front+23), fill=STEEL_DARK, outline=INK)
    v.draw.line((x+4, front+18, x+4, front+21), fill=STEEL_LIGHT)
    v.draw.point(((right-2, front+15), (x+2, front+35)), fill=WOOD)


def linen_rack(v):
    legs(v, 32, 16, 11)
    v.block((2, 1, 30, 15), 3, 5, STEEL, STEEL_DARK)
    v.block((9, 3, 26, 13), 5, 14, OLIVE_LIGHT, OLIVE)
    left, _, right, front = v.bounds((9, 3, 26, 13), 14)
    v.draw.line((left+1, front+4, right-1, front+4), fill=INK)
    for x in (left+3, right-3):
        v.draw.line((x, front+3, x, front+5), fill=BRASS)
    v.block((1, 1, 31, 15), 15, 18, STEEL_LIGHT, STEEL)
    for x, right, count in ((3, 16, 3), (18, 29, 2)):
        for layer in range(count):
            high = 20 + 3*layer
            v.block((x, 3, right, 13), high-3, high, LINEN, FOLD)
        v.surface((x+2, 5, right-2, 6), high, IVORY)


def towel_rail(d):
    d.line((2, 5, 29, 5), fill=INK, width=3)
    d.line((3, 4, 28, 4), fill=STEEL_LIGHT)
    for col in (2, 27):
        box(d, (col, 2, col+3, 7), STEEL_DARK)
    for col in (6, 17):
        box(d, (col, 4, col+9, 15), LINEN, IVORY)
        d.line((col+1, 11, col+8, 11), fill=FOLD)
        d.line((col+1, 13, col+8, 13), fill=TEAL)
        d.line((col+7, 6, col+7, 10), fill=FOLD)


def wall_basin(d):
    d.line((17, 15, 17, 28, 15, 29, 15, 31), fill=INK, width=4)
    d.line((17, 15, 17, 27, 15, 29, 15, 30), fill=STEEL_LIGHT, width=2)
    d.rounded_rectangle((2, 8, 29, 23), radius=4, fill=ENAMEL, outline=INK)
    d.rounded_rectangle((5, 10, 26, 19), radius=3, fill=GLASS, outline=STEEL_LIGHT)
    d.line((7, 17, 24, 17), fill=STEEL)
    d.ellipse((13, 14, 18, 17), fill=INK, outline=STEEL)
    d.line((15, 1, 15, 8, 15, 11), fill=INK, width=3)
    d.line((15, 2, 15, 9), fill=STEEL_LIGHT)
    for x in (8, 22):
        d.line((x, 4, x, 9), fill=STEEL_DARK, width=2)
        d.line((x-2, 4, x+2, 4), fill=ENAMEL)
    d.line((6, 21, 12, 21), fill="#836452")


def dispenser(d, mask):
    box(d, (1, 2, 14, 29), OLIVE, STEEL_LIGHT)
    d.rectangle((3, 5, 12, 16), fill=GLASS)
    if mask:
        d.arc((3, 7, 12, 16), 0, 180, fill=LINEN)
        d.polygon(((5, 8), (10, 8), (11, 12), (9, 14), (6, 14), (4, 12)), fill=MINT)
        d.line((5, 10, 10, 10), fill=GREEN)
        d.line((6, 12, 9, 12), fill=GREEN)
    else:
        d.polygon(((4, 11), (4, 9), (6, 11), (6, 6), (7, 6), (7, 9), (8, 7),
                   (10, 7), (10, 13), (9, 15), (6, 15)), fill=LINEN)
    d.rectangle((3, 18, 12, 25), fill=INK)
    for y in (19, 21, 23):
        d.line((4, y, 11, y), fill=FOLD if y == 23 else LINEN)
    d.line((5, 27, 10, 27), fill=STEEL_LIGHT)


def mask_box(d):
    dispenser(d, True)


def glove_box(d):
    dispenser(d, False)


def dial_phone(d):
    d.line((8, 18, 8, 25, 10, 29, 14, 30, 17, 27, 19, 24, 19, 20),
           fill=INK, width=3)
    d.line((8, 20, 9, 25, 11, 28, 14, 29, 17, 26, 19, 23), fill="#865647")
    d.rounded_rectangle((10, 3, 26, 22), radius=2, fill="#7d4942", outline=INK)
    d.line((12, 4, 24, 4), fill="#b46f54")
    d.line((14, 7, 22, 7), fill="#402a2b")
    d.rounded_rectangle((4, 4, 10, 20), radius=2, fill="#9a543f", outline=INK)
    d.line((6, 8, 6, 15), fill="#c47a57")
    d.ellipse((13, 9, 24, 20), fill=WOOD, outline=INK)
    d.ellipse((16, 12, 21, 17), fill="#8d6652", outline=BRASS)
    d.point(((18, 10), (15, 12), (14, 15), (17, 18), (21, 18), (23, 15), (22, 12)), fill=IVORY)
    d.point((23, 6), fill=AMBER)


def bed_services(d):
    box(d, (1, 3, 30, 13), STEEL_DARK, STEEL_LIGHT)
    for x, light in ((5, RED), (11, AMBER), (17, OLIVE_LIGHT)):
        d.rectangle((x, 6, x+3, 9), fill=light, outline=INK)
    d.rectangle((23, 6, 27, 10), fill=LINEN, outline=INK)
    d.point(((24, 8), (26, 8)), fill=INK)
    d.line((26, 13, 26, 15), fill=INK)


GAME_PROPS = (
    *(prop for prop in PROPS if prop.id in {"med_recovery_bed", "med_bedside_table", "med_cage_sconce"}),
    furniture(preop_locker, "Санитарный шкаф", 1, 1, 41),
    furniture(linen_rack, "Стеллаж с бельём и футляром", 2, 1, 28),
    wall(towel_rail, "Держатель с полотенцами", 2, 1),
    wall(wall_basin, "Подвесная раковина", 2, 2),
    wall(mask_box, "Диспенсер масок", 1, 2),
    wall(glove_box, "Диспенсер перчаток", 1, 2),
    wall(dial_phone, "Дисковый телефон", 2, 2),
    wall(bed_services, "Панель над койкой", 2, 1),
)


def medical_game_sprites():
    """Adapt the bedside and reference artwork to the shared sprite catalog."""
    result = {"objects": {}, "wall_objects": {}}
    for prop in GAME_PROPS:
        result[prop.category][prop.id] = (prop.name, {prop.facing: (prop.sprite(), (prop.width, prop.depth))})
    return result
