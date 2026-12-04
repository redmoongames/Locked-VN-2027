"""Draw the native-pixel furniture for the kitchen and closet, in both facings."""

from dataclasses import dataclass
from random import Random

from PIL import Image, ImageDraw

from cemetery_art import CEMETERY_OBJECTS
from darkroom_art import DARKROOM_FURNITURE_ART

TILE = 16
SINGLE_BED_SIZE = (2, 3)
ARMCHAIR_SIZE = (2, 2)
DARK = "#241f25"
WOOD = "#69483e"
EDGE = "#a8785a"
LITE = "#8c614c"
TEAL = "#466068"
METAL = "#9caa9f"
IVORY = "#b8ae98"


@dataclass(frozen=True)
class Furniture:
    name: str
    width: int
    depth: int
    rise: int
    state: str = ""
    frames: int = 1

    def floor(self, side):
        return (self.depth, self.width) if side else (self.width, self.depth)


FURNITURE = {
    "sink": Furniture("Мойка", 2, 1, 21, "kitchen_leak", 8),
    "kitchen_sink": Furniture("Мойка Хоши", 2, 1, 21),
    "counter": Furniture("Разделочный стол у стены", 3, 1, 19),
    "prep_table": Furniture("Разделочный стол", 3, 2, 18),
    "stove": Furniture("Эмалированная плита с духовкой", 2, 1, 20, "kitchen_floor", 10),
    "stove_hoshi": Furniture("Чугунная плита с духовкой", 2, 1, 20),
    "hob_base": Furniture("Тумба с двумя конфорками", 1, 1, 18),
    "pantry": Furniture("Полка для припасов", 2, 1, 36),
    "fuel": Furniture("Ящик с дровами", 1, 1, 5),
    "buffet": Furniture("Застеклённый буфет", 3, 2, 28),
    "card_table": Furniture("Карточный стол", 3, 2, 12),
    "chair": Furniture("Стул", 1, 1, 18),
    "fallen_chair": Furniture("Опрокинутый стул", 2, 1, 3, "kitchen_floor", 10),
    "drawer": Furniture("Выпавший ящик", 1, 1, 5, "kitchen_pile", 9),
    "armchair": Furniture("Продавленное кресло", *ARMCHAIR_SIZE, 13, "kitchen_pile", 9),
    "lounge_chair": Furniture("Кресло", *ARMCHAIR_SIZE, 13),
    "loose_top": Furniture("Столешница на ребре", 2, 1, 12, "kitchen_pile", 9),
    "basin": Furniture("Эмалированный таз", 1, 1, 2, "kitchen_leak", 8),
    "mari_bed": Furniture("Двуспальная кровать Мари", 3, 3, 13, "mari_bed", 29),
    "screen": Furniture("Складная ширма", 2, 1, 21),
    "covered_screen": Furniture("Ширма под чехлом", 3, 1, 33),
    "umbrella_stand": Furniture("Зонтичница с тростью", 1, 1, 25),
    "travel_case": Furniture("Старый чемодан", 2, 1, 9),
    "tall_supply_cabinet": Furniture("Высокий шкаф с припасами", 2, 1, 47),
    "standing_coat_rack": Furniture("Напольная вешалка", 2, 1, 43),
    "bed": Furniture("Односпальная кровать Хоши", *SINGLE_BED_SIZE, 13, "bed", 33),
    "single_bed": Furniture("Односпальная кровать", *SINGLE_BED_SIZE, 13),
    "floor_mattress": Furniture("Матрас на полу", *SINGLE_BED_SIZE, 7),
    "photo_desk": Furniture("Стол со снимками", 2, 1, 16),
    "photo_box": Furniture("Ящик Хоши", 1, 1, 4),
    "darkroom_enlarger": Furniture("Стол с фотоувеличителем", 2, 1, 34),
    "darkroom_rinse_sink": Furniture("Ванна для промывки снимков", 2, 1, 22),
    "darkroom_drying_cabinet": Furniture("Шкаф для сушки плёнки", 1, 1, 34),
    "darkroom_tray_cart": Furniture("Тележка с фотокюветами", 1, 1, 16),
    **{key: Furniture(name, *dimensions) for key, (name, dimensions, _) in CEMETERY_OBJECTS.items()},
    "workbench": Furniture("Верстак", 4, 2, 17),
    "dining_table": Furniture("Обеденный стол", 5, 2, 15),
    "photo_bench": Furniture("Стол для проявки", 5, 1, 19),
    "waiting_bench": Furniture("Скамья", 2, 1, 13),
    "archive_shelf": Furniture("Архивная секция", 4, 1, 28),
    "rolltop": Furniture("Письменный стол", 4, 2, 29),
    "guest_book": Furniture("Консоль с гостевой книгой", 2, 1, 17),
    "card_index": Furniture("Картотека", 1, 1, 30),
    "floor_clock_narrow": Furniture("Узкие напольные часы", 1, 1, 2 * TILE),
    "floor_clock_wide": Furniture("Широкие напольные часы", 2, 1, 2 * TILE),
    "bar_counter": Furniture("Барная стойка · прямой модуль", 1, 1, 18),
    "bar_corner": Furniture("Барная стойка · угловой модуль", 1, 1, 18),
    "bar_corner_reverse": Furniture("Барная стойка · обратный угловой модуль", 1, 1, 18),
    "bar_service": Furniture("Барная стойка · бутылки и бокалы", 1, 1, 27),
    "bar_stool": Furniture("Барный табурет", 1, 1, 14),
}


def image(size):
    canvas = Image.new("RGBA", size)
    return canvas, ImageDraw.Draw(canvas)


def line(draw, points, color, width=1):
    draw.line(points, fill=color, width=width)


def panel(draw, bounds, splits=1, color="#51353a"):
    x0,y0,x1,y1 = bounds
    if y1-y0 < 5:
        return
    span = (x1-x0+1)//splits
    for i in range(splits):
        x = x0+i*span
        r = x+span-2
        if r-x < 3:
            continue
        draw.rectangle((x,y0,r,y1), fill=color, outline=DARK)
        line(draw, [(x+1,y0+1),(r-1,y0+1)], LITE)
        draw.point((r-2, (y0+y1)//2), fill=IVORY)


class FurnitureView:
    """Draw grid-aligned surfaces from one floor plan in either facing."""

    def __init__(self, draw, spec, side):
        self.draw = draw
        self.width = spec.width * TILE
        self.depth = spec.depth * TILE
        self.rise = spec.rise
        self.side = side

    def bounds(self, plan, height):
        left, back, right, front = plan
        if self.side:
            left, back, right, front = back, self.width - right, front, self.width - left
        y = self.rise - height
        return left, back + y, right - 1, front + y - 1

    def surface(self, plan, height, fill, outline=None):
        self.draw.rectangle(self.bounds(plan, height), fill=fill, outline=outline)

    def oval(self, plan, height, fill, outline=None):
        self.draw.ellipse(self.bounds(plan, height), fill=fill, outline=outline)

    def polygon(self, plan, height, fill, outline=None):
        points = [self.bounds((x, y, x + 1, y + 1), height)[:2] for x, y in plan]
        self.draw.polygon(points, fill=fill, outline=outline)

    def block(self, plan, base, height, top, face):
        left, _, right, front = self.bounds(plan, height)
        self.draw.rectangle((left, front, right, front + height - base), fill=face, outline=DARK)
        self.surface(plan, height, top, DARK)


def bar_cabinet(view, key):
    walnut, varnish, brass = "#4a3031", "#76513e", "#b38b58"
    view.block((1, 0, 15, 16), 0, 15, walnut, walnut)
    left, _, right, front = view.bounds((1, 0, 15, 16), 15)
    panel(view.draw, (left+1, front+3, right, front+12), color="#623b34")
    view.draw.line((left, front+13, right, front+13), fill=brass)

    if key in ("bar_corner", "bar_corner_reverse"):
        # The inside corner of the top is recessed where the two runs meet.
        edge = ((0, 0), (15, 0), (15, 11), (11, 11), (11, 15), (0, 15))
        inlay = ((1, 1), (14, 1), (14, 9), (9, 9), (9, 14), (1, 14))
        if key == "bar_corner_reverse":
            edge = tuple((15-x, 15-y) for x, y in edge)
            inlay = tuple((15-x, 15-y) for x, y in inlay)
        view.polygon(edge, 18, varnish, DARK)
        view.polygon(inlay, 18, "#6e473a", brass)
    else:
        view.block((0, 0, 16, 16), 15, 18, varnish, "#623b34")
        view.surface((0, 2, 16, 13), 18, "#6e473a")
        view.surface((0, 2, 16, 3), 18, EDGE)
        view.surface((0, 12, 16, 13), 18, brass)
        view.surface((2, 5, 10, 6), 18, "#956448")
        view.surface((7, 9, 15, 10), 18, "#573b36")

    if key == "bar_service":
        view.block((2, 5, 6, 9), 18, 24, "#718e82", "#365351")
        view.block((3, 5, 5, 8), 23, 27, brass, "#796246")
        view.block((7, 4, 11, 8), 18, 23, "#bf8e59", "#805234")
        view.block((8, 5, 10, 7), 23, 26, IVORY, brass)
        view.oval((11, 8, 15, 12), 21, METAL, "#586970")
        view.oval((12, 9, 14, 11), 21, "#40525b")


def bar_stool(view):
    for x, y in ((4, 4), (10, 4), (4, 10), (10, 10)):
        view.block((x, y, x+2, y+2), 0, 9, EDGE, WOOD)
    view.block((4, 10, 12, 12), 3, 4, "#ad8555", WOOD)
    view.oval((2, 2, 14, 14), 11, "#382728", DARK)
    view.oval((2, 2, 14, 14), 14, "#723b45", DARK)
    view.oval((4, 3, 12, 10), 14, "#8f4e53")
    view.surface((5, 4, 10, 5), 14, "#b57263")


def chair(view):
    for back in (2, 11):
        for left in (2, 11):
            view.block((left, back, left + 3, back + 3), 0, 9, WOOD, WOOD)

    view.block((1, 2, 15, 15), 8, 11, LITE, WOOD)
    view.surface((2, 3, 14, 14), 11, TEAL)
    view.surface((3, 4, 13, 5), 11, "#6e7c7d")
    view.surface((3, 12, 13, 13), 11, "#344450")

    for left in (2, 11):
        view.block((left, 2, left + 3, 5), 10, 18, LITE, WOOD)
    view.block((2, 2, 14, 5), 16, 18, EDGE, WOOD)
    view.surface((3, 3, 13, 4), 18, LITE)
    view.block((4, 2, 12, 4), 12, 14, EDGE, WOOD)


def photo_desk(view):
    for back in (2, 11):
        for left in (2, 27):
            view.block((left, back, left + 3, back + 3), 0, 12, EDGE, WOOD)

    drawers = (2, 3, 12, 14)
    view.block(drawers, 2, 12, LITE, "#51353a")
    if not view.side:
        left, _, _, front = view.bounds(drawers, 12)
        for y in (front + 4, front + 8):
            view.draw.line((left + 1, y - 1, left + 8, y - 1), fill=WOOD)
            view.draw.line((left + 4, y, left + 5, y), fill=IVORY)

    view.block((1, 1, 31, 15), 11, 14, EDGE, WOOD)
    view.surface((2, 2, 30, 14), 14, LITE)
    view.surface((3, 3, 29, 4), 14, EDGE)
    view.surface((3, 12, 29, 14), 14, WOOD)

    # The same camera and prints turn with the worktop.
    view.block((7, 7, 11, 12), 14, 16, METAL, TEAL)
    view.block((5, 4, 13, 9), 14, 18, "#383842", TEAL)
    view.surface((6, 5, 12, 6), 18, METAL)
    view.surface((8, 10, 10, 11), 16, "#383842")
    view.surface((17, 4, 24, 10), 14, IVORY)
    view.surface((18, 5, 23, 8), 14, TEAL)
    view.surface((22, 7, 29, 13), 14, METAL)
    view.surface((23, 8, 28, 11), 14, "#745860")


def cabinet(key, view, frame):
    width, depth = view.width, view.depth
    body = (2, 2, width - 2, depth - 2)
    height = view.rise - 5
    tall = key in ('pantry', 'buffet')
    case = '#654544' if key == 'buffet' else WOOD
    view.block(body, 0, height, LITE, case)
    if tall:
        view.block((1, 1, width - 1, depth - 1), height, height + 3, EDGE, WOOD)
        view.surface((3, 3, width - 3, depth - 3), height + 3, LITE, WOOD)
        for offset in range(7, depth - 4, 6):
            view.surface((4, offset, width - 4, offset + 1), height + 3, WOOD)
            view.surface((6, offset + 1, width - 6, offset + 2), height + 3, EDGE)

    left, _, right, front = view.bounds(body, height)
    if view.side:
        view.draw.line((left + 2, front + 2, right - 2, front + 2), fill=EDGE)
        view.draw.line((left + 2, front + height - 2, right - 2, front + height - 2), fill=DARK)
    elif key == 'sink' and frame < 6:
        view.draw.rectangle((left + 2, front + 2, right - 2, front + height - 2), fill=DARK)
        view.draw.line((left + 7, front + 3, left + 7, front + 10, right - 6, front + 10), fill=TEAL, width=2)
        view.draw.point((left + 11, front + 11 + frame % 3), fill='#91adad')
    elif tall:
        shelf_fill = '#303541' if key == 'buffet' else '#3d3035'
        for y in range(front + 4, front + height - 7, 9):
            view.draw.rectangle((left + 3, y, right - 3, y + 6), fill=shelf_fill, outline=DARK)
            for i, x in enumerate(range(left + 5, right - 6, 6)):
                color = (TEAL, '#9caa9f', '#8b7056')[i % 3]
                view.draw.rectangle((x, y + 2 + i % 2, x + 2, y + 5), fill=color)
            view.draw.line((left + 3, y + 7, right - 3, y + 7), fill=EDGE)
        if key == 'buffet':
            middle = (left + right) // 2
            view.draw.line((middle, front + 3, middle, front + height - 8), fill=LITE, width=2)
        panel(view.draw, (left + 2, front + height - 8, right - 1, front + height - 2), 2)
    else:
        panel(view.draw, (left + 2, front + 3, right - 1, front + height - 2), 3 if key == 'counter' else 2)

    if key in ('sink', 'counter'):
        cap = '#787f77' if key != 'counter' else EDGE
        top = (1, 1, width - 1, depth - 1)
        view.block(top, height - 1, height + 1, cap, case)
        height += 1
    if key == 'sink':
        view.oval((5, 4, 25, 13), height, '#354a51', METAL)
        view.oval((7, 6, 23, 12), height, '#273e46')
        view.surface((18, 8, 20, 10), height, METAL)
        view.block((14, 2, 17, 5), height, height + 5, IVORY, METAL)
        view.surface((15, 3, 20, 5), height + 5, METAL)
    elif key == 'counter':
        chopping_board(view, 5, 3, height)
        view.oval((35, 4, 44, 13), height, '#78574c', DARK)
        view.oval((36, 5, 43, 12), height, IVORY)
        view.surface((38, 6, 40, 8), height, '#8a8f7a')


def burner(view, x, y, top):
    view.oval((x - 3, y - 2, x + 4, y + 3), top, '#4b4d50', '#292a31')
    view.surface((x - 1, y - 1, x + 2, y + 2), top, '#292a31')
    view.surface((x, y, x + 1, y + 1), top, '#8e8385')


def kettle(view, x, y, top):
    view.oval((x - 4, y - 3, x + 5, y + 4), top + 2, TEAL, DARK)
    view.surface((x - 5, y, x - 2, y + 2), top + 2, '#53605f')
    view.oval((x - 3, y - 3, x + 4, y + 3), top + 4, '#8a9184', '#344450')
    view.surface((x - 1, y - 1, x + 2, y + 1), top + 5, METAL)


def kitchen_range(key, view, frame):
    width, depth = view.width, view.depth
    compact = key == 'hob_base'
    cast_iron = key == 'stove_hoshi'
    height = view.rise - 4
    body = (2, 2, width - 2, depth - 2)
    body_color = {'hob_base': WOOD, 'stove_hoshi': '#42464a', 'stove': '#68716b'}[key]
    plate_color = '#585f61' if cast_iron else '#8a9184'
    view.block((3, 3, width - 3, depth - 2), 0, 3, DARK, DARK)
    view.block(body, 2, height, LITE, body_color)
    view.block((1, 1, width - 1, depth - 1), height - 2, height, plate_color, body_color)

    left, _, right, front = view.bounds(body, height)
    d = view.draw
    if view.side:
        d.line((left + 2, front + 3, right - 2, front + 3), fill=METAL)
        d.rectangle((left + 2, front + 6, right - 2, front + height - 4), outline=DARK)
    elif compact:
        panel(d, (left + 1, front + 4, right, front + height - 3))
        d.point((left + 3, front + 3), fill=METAL)
        d.point((right - 3, front + 3), fill=METAL)
    else:
        d.rectangle((left + 3, front + 5, right - 3, front + height - 3),
                    fill='#292a31', outline=DARK)
        d.line((left + 7, front + 6, right - 7, front + 6), fill=METAL)
        d.rectangle((left + 6, front + 8, right - 6, front + 11), fill='#42464a', outline='#4b4d50')
        for x in range(left + 5, right - 3, 6):
            d.point((x, front + 3), fill=IVORY)

    centers = ((5, 5), (10, 10)) if compact else ((8, 5), (23, 5), (8, 10), (23, 10))
    for x, y in centers:
        burner(view, x, y, height)
    if cast_iron or (key == 'stove' and frame >= 9):
        kettle(view, 23, 9, height)


def chopping_board(view, left, back, top):
    view.surface((left, back, left + 24, back + 10), top, '#b68e64', WOOD)
    view.surface((left + 2, back + 1, left + 20, back + 2), top, EDGE)
    view.surface((left + 17, back + 5, left + 22, back + 7), top, '#d4c3ab')
    view.surface((left + 21, back + 5, left + 23, back + 7), top, DARK)
    for x, y in ((4, 5), (7, 3), (10, 6)):
        view.oval((left + x, back + y, left + x + 3, back + y + 2), top, '#637469')


def table(key, view):
    width, depth = view.width, view.depth
    top = view.rise - 2
    for back in (3, depth - 6):
        for left in (3, width - 6):
            view.block((left, back, left + 3, back + 3), 0, top, LITE, EDGE)
    if key == 'prep_table':
        view.block((5, 5, width - 5, depth - 5), 3, 5, WOOD, DARK)
    view.block((1, 1, width - 1, depth - 1), top - 4, top, EDGE, WOOD)
    view.surface((3, 3, width - 3, depth - 3), top, WOOD)
    if key == 'card_table':
        view.surface((4, 4, width - 4, depth - 4), top, '#75474b', LITE)
        for x, y in ((24, 10), (28, 13), (32, 10)):
            view.surface((x, y, x + 6, y + 8), top, IVORY, '#988571')
            view.surface((x + 2, y + 3, x + 4, y + 5), top, '#733e42')
        view.oval((10, 11, 16, 17), top, '#5d4144', '#af9270')
    elif key == 'dining_table':
        view.surface((30, 2, 50, 30), top, '#827073', '#584b54')
        view.surface((33, 3, 35, 29), top, '#9e8580')
        view.surface((45, 3, 47, 29), top, '#9e8580')
        for x in (11, 40, 69):
            for y in (8, 24):
                view.oval((x - 4, y - 4, x + 5, y + 5), top, '#b0a399', '#665854')
                view.oval((x - 2, y - 2, x + 3, y + 3), top, '#ded0ab')
    elif key == 'photo_bench':
        for x, glaze in ((5, '#686a60'), (26, '#586462'), (47, '#5c4d51')):
            view.surface((x, 3, x + 18, 12), top, METAL, DARK)
            view.surface((x + 2, 5, x + 16, 10), top, glaze)
        view.surface((32, 6, 39, 9), top, IVORY)
        view.surface((34, 7, 37, 8), top, '#6e7c7d')
        view.surface((52, 4, 54, 11), top + 1, '#a08a75')
        view.surface((62, 4, 64, 11), top + 1, '#a08a75')
        for x, color in ((69, '#535c75'), (74, '#65584a')):
            view.block((x, 4, x + 3, 8), top, top + 3, METAL, color)
    elif key == 'prep_table':
        chopping_board(view, 6, 11, top)
        view.oval((34, 7, 43, 16), top, '#9a8b8b', DARK)
        view.oval((36, 9, 41, 14), top, '#5d5c51')
        view.surface((34, 20, 42, 26), top, '#a08a75', '#786053')
        view.surface((36, 21, 37, 25), top, '#c0b3a5')
    else:
        view.surface((5, 5, 29, 21), top, '#65584a', EDGE)
        view.block((39, 4, 55, 11), top, top + 5, '#53605f', '#344450')
        view.surface((45, 10, 49, 18), top + 2, METAL, DARK)
        view.surface((10, 9, 20, 11), top, METAL)
        view.surface((17, 9, 20, 15), top, METAL)
        view.surface((25, 15, 34, 18), top, '#b68e64', WOOD)
        view.oval((47, 21, 53, 26), top, '#a08a75', DARK)


def waiting_bench(view):
    for x in (2, 27):
        view.block((x, 2, x + 3, 5), 0, 13, LITE, WOOD)
        view.block((x, 11, x + 3, 14), 0, 7, LITE, WOOD)
    view.block((1, 2, 31, 5), 9, 13, EDGE, WOOD)
    view.surface((3, 3, 29, 4), 13, LITE)
    view.block((1, 4, 31, 15), 5, 8, EDGE, WOOD)
    for y in (5, 8, 11):
        view.surface((3, y, 29, y + 1), 8, '#b68e64')
        view.surface((3, y + 1, 29, y + 2), 8, WOOD)


def archive_shelf(view):
    top = view.rise - 3
    body = (2, 2, 62, 14)
    view.block(body, 0, top, LITE, '#51353a')
    view.block((1, 1, 63, 15), top - 1, top + 2, EDGE, WOOD)
    view.surface((4, 3, 60, 7), top + 2, LITE, WOOD)
    view.surface((4, 9, 60, 13), top + 2, LITE, WOOD)

    left, _, right, front = view.bounds(body, top)
    if view.side:
        for y in (front + 4, front + 12, front + 20):
            view.draw.line((left + 2, y, right - 2, y), fill=EDGE)
        return
    for bay in (left + 3, left + 31):
        for row in (front + 4, front + 14):
            view.draw.rectangle((bay, row, bay + 24, row + 7), fill='#30252a', outline=DARK)
            for i, x in enumerate(range(bay + 2, bay + 23, 4)):
                y = row + 1 + (i + row) % 3
                color = (TEAL, '#786053', '#827073', '#8e8385')[i % 4]
                view.draw.rectangle((x, y, x + 2, row + 6), fill=color)
                view.draw.point((x + 1, row + 5), fill='#a08a75')
            view.draw.line((bay, row + 7, bay + 24, row + 7), fill=EDGE)


def rolltop_desk(view):
    top = view.rise - 3
    width, depth = view.width, view.depth
    for pedestal in ((2, 2, 16, depth - 2), (width - 16, 2, width - 2, depth - 2)):
        view.block(pedestal, 1, top, LITE, '#51353a')
        left, _, right, front = view.bounds(pedestal, top)
        if view.side:
            view.draw.rectangle((left + 2, front + 4, right - 2, front + 20), outline=EDGE)
        else:
            for y in range(front + 5, front + 22, 7):
                view.draw.rectangle((left + 1, y - 2, right - 1, y + 3), fill=WOOD, outline=DARK)
                middle = (left + right) // 2
                view.draw.line((middle - 2, y, middle + 2, y), fill=IVORY)
    view.block((1, 1, width - 1, depth - 1), top - 4, top, EDGE, WOOD)
    view.surface((3, 5, width - 3, depth - 3), top, LITE, WOOD)
    view.surface((17, 9, width - 17, depth - 7), top, '#4e5550', '#344450')
    view.surface((19, 10, width - 19, 11), top, '#6e7c7d')
    view.surface((5, depth - 5, width - 5, depth - 4), top, EDGE)
    view.block((3, 1, width - 3, 5), top, view.rise, EDGE, WOOD)
    view.surface((5, 2, width - 5, 3), view.rise, LITE)


def guest_book_console(view):
    top = view.rise - 2
    for back in (3, 10):
        for left in (3, 26):
            view.block((left, back, left + 3, back + 3), 0, top, LITE, WOOD)
    view.block((1, 1, 31, 15), top - 4, top, EDGE, WOOD)
    view.surface((3, 3, 29, 13), top, LITE, WOOD)
    view.polygon(((8, 5), (15, 5), (22, 4), (25, 6), (24, 12),
                  (16, 12), (8, 13)), top + 1, IVORY, '#786053')
    view.surface((16, 5, 17, 12), top + 1, '#9a8b8b')
    for y in (7, 9, 11):
        view.surface((10, y, 14, y + 1), top + 1, '#a08a75')
        view.surface((19, y - 1, 23, y), top + 1, '#a08a75')


def card_index(view):
    body = (2, 2, 14, 14)
    height = view.rise - 2
    view.block(body, 0, height, LITE, WOOD)
    view.block((1, 1, 15, 15), height - 2, height + 1, EDGE, WOOD)
    view.surface((3, 3, 13, 13), height + 1, LITE, WOOD)
    left, _, right, front = view.bounds(body, height)
    if view.side:
        view.draw.rectangle((left + 2, front + 4, right - 2, front + 25), outline=EDGE)
        return
    for y in range(front + 4, front + 24, 6):
        view.draw.rectangle((left + 1, y, right - 1, y + 5), fill='#51353a', outline=DARK)
        view.draw.line((left + 2, y + 1, right - 2, y + 1), fill=EDGE)
        view.draw.line((left + 4, y + 2, left + 7, y + 2), fill=IVORY)
        view.draw.line((left + 4, y + 4, left + 7, y + 4), fill='#a08a75')


def floor_clock(view):
    width = view.width
    wide = width > TILE
    body = (2, 2, width - 2, 10)
    view.block((1, 3, width - 1, 16), 0, 4, EDGE, '#51353a')
    view.surface((3, 10, width - 3, 13), 4, WOOD)
    view.block(body, 4, 24, LITE, WOOD)
    view.block((1, 1, width - 1, 10), 22, 25, EDGE, '#51353a')
    view.surface((3, 3, width - 3, 8), 25, LITE, WOOD)
    view.surface((4, 5, width - 4, 6), 25, '#b68e64')

    left, _, right, front = view.bounds(body, 24)
    d = view.draw
    if view.side:
        d.rectangle((left + 1, front + 3, right - 1, front + 18), outline=EDGE)
        d.line((left + 3, front + 4, left + 3, front + 17), fill=LITE)
        return

    center = width // 2
    cy, radius = front + 6, 5 if wide else 4
    d.ellipse((center - radius, cy - radius, center + radius, cy + radius),
              fill=IVORY, outline='#51404d')
    d.line((center - 2, cy + 1, center, cy, center + 1, cy - 2), fill=DARK)
    for x, y in ((center, cy + radius - 1), (center + radius - 1, cy)):
        d.point((x, y), fill='#8e8385')
    glass_top, glass_bottom = front + 12, front + 19
    glass_width = 6 if wide else 4
    d.rectangle((center - glass_width, glass_top, center + glass_width, glass_bottom),
                fill='#344450', outline=DARK)
    d.line((center, glass_top + 1, center, glass_bottom - 2), fill='#a08a75')
    d.ellipse((center - 2, glass_bottom - 4, center + 2, glass_bottom - 1), fill='#b68e64')
    d.point((center - 1, glass_bottom - 3), fill=IVORY)
    if wide:
        for x in (left + 3, right - 3):
            d.line((x, front + 2, x, glass_bottom), fill=EDGE)


def draw_bed(key, view, frame):
    width, depth = view.width, view.depth
    wide = key == 'mari_bed'
    if key == 'single_bed':
        frame = FURNITURE['bed'].frames - 1
    frame_height = 5
    head = (1, 2, width - 1, 5)
    foot = (1, depth - 5, width - 1, depth - 2)
    for back in (2, depth - 5):
        for left in (1, width - 4):
            view.block((left, back, left + 3, back + 3), 0, 9, EDGE, WOOD)
    view.block(head, 3, 14, EDGE, WOOD)
    view.surface((3, 3, width - 3, 4), 14, LITE)
    view.block((2, 5, width - 2, depth - 5), 3, frame_height, '#30252a', WOOD)
    slats = list(range(7, depth - 6, 4))
    for y in slats[:2 + frame // 2]:
        view.surface((3, y, width - 3, y + 2), frame_height, LITE)
    for left in (1, width - 3):
        view.block((left, 5, left + 2, depth - 5), 3, 7, EDGE, WOOD)
    mattress_start = 9 if wide else 16
    if frame >= mattress_start:
        lift = max(0, 4 - (frame - mattress_start))
        view.block((2, 5, width - 2, depth - 5), 7 + lift, 10 + lift, '#c0b3a5', '#8e8385')
        view.surface((3, 6, width - 3, depth - 7), 10 + lift, '#d4c3ab', '#9a8b8b')
    if wide:
        pillows = ((4, width // 2 - 2, 14), (width // 2 + 2, width - 4, 17))
    else:
        pillows = ((width // 2 - 8, width // 2 + 8, 20),)
    for left, right, start in pillows:
        if frame >= start:
            view.surface((left, 7, right, 15), 11 + max(0, 2 - (frame - start)), '#e1d3c3', '#9a8b8b')
    cover_start = 19 if wide else 21
    if frame >= cover_start:
        last_frame = FURNITURE['mari_bed' if wide else 'bed'].frames - 1
        hem = 19 + (depth - 24) * (frame - cover_start) // (last_frame - cover_start)
        cover, light, shadow = {
            'mari_bed': ('#345f91', '#83a9ca', '#273e64'),
            'bed': ('#9f3c44', '#d56762', '#5e2938'),
            'single_bed': ('#535c75', '#83819b', '#344450'),
        }[key]
        view.surface((3, 16, width - 3, hem), 11, cover, shadow)
        view.surface((4, 17, width - 4, 18), 11, light)
        if hem >= 23:
            for x in range(5, width - 4, 6):
                view.surface((x, 19, x + 1, hem - 2), 11, shadow)
            view.surface((4, hem - 2, width - 4, hem - 1), 11, light)
    view.block(foot, 3, 9, EDGE, WOOD)


def floor_mattress(view):
    width, depth, height = view.width, view.depth, view.rise
    plan = (1, 1, width - 1, depth - 1)
    for level, fill, outline in (
        (0, '#8e8385', DARK),
        (2, '#c0b3a5', '#9a8b8b'),
        (height, '#d4c3ab', DARK),
    ):
        view.draw.rounded_rectangle(view.bounds(plan, level), radius=3, fill=fill, outline=outline)
    view.draw.rounded_rectangle(view.bounds((2, 2, width - 2, depth - 2), height),
                                radius=2, outline='#b8ae98')
    for y in range(8, depth - 4, 8):
        view.surface((4, y, width - 4, y + 1), height, '#b8ae98')
        for x in (width // 3, 2 * width // 3):
            view.surface((x - 1, y, x + 1, y + 1), height, '#9a8b8b')

    for stain in ((4, 5, 8, 8), (24, 14, 29, 19), (3, 34, 8, 39), (10, 41, 19, 45)):
        view.oval(stain, height, '#b5a589')
    view.oval((12, 42, 17, 44), height, '#a9957b')
    mattress_bedding(view, height)


def mattress_bedding(view, height):
    view.oval((5, 6, 27, 16), height, '#a2937f')
    pillow = ((6, 4), (21, 4), (25, 6), (26, 12), (23, 14), (9, 14), (6, 12), (7, 8))
    view.polygon(pillow, height + 2, '#afa187', '#776b60')
    view.polygon(((8, 6), (19, 5), (23, 7), (20, 7), (15, 6), (9, 8)), height + 2, '#c3b69a')
    view.oval((15, 8, 22, 12), height + 2, '#9a866d')
    view.polygon(((8, 10), (10, 11), (14, 12), (10, 12)), height + 2, '#847662')

    blanket = ((7, 23), (10, 20), (17, 20), (20, 17), (25, 19), (27, 25), (26, 28),
               (28, 32), (27, 39), (23, 41), (20, 44), (15, 40), (10, 41),
               (5, 38), (7, 33), (4, 30))
    view.polygon(blanket, height, '#9e927c')
    view.polygon(blanket, height + 2, '#62695f', '#414743')
    view.polygon(((8, 24), (13, 22), (19, 22), (24, 20), (25, 23),
                  (19, 27), (13, 27), (7, 30)), height + 2, '#797c6c')
    view.polygon(((25, 25), (21, 29), (15, 30), (10, 35), (8, 34),
                  (12, 29), (18, 28)), height + 2, '#444b47')
    view.polygon(((9, 37), (15, 32), (21, 32), (25, 29), (27, 33),
                  (24, 37), (19, 37), (15, 39)), height + 3, '#747666', '#4b514a')
    view.polygon(((23, 36), (20, 38), (20, 41), (16, 38)), height + 2, '#484f4a')
    view.oval((13, 33, 19, 36), height + 3, '#8e8b75')
    view.surface((10, 37, 13, 38), height + 3, '#a19a82')


def screen(view):
    for left, back, right in ((2, 4, 16), (16, 7, 30)):
        view.block((left, back, right, back + 3), 2, 19, '#8a6c76', '#635268')
        if not view.side:
            x, _, end, y = view.bounds((left, back, right, back + 3), 19)
            view.draw.rectangle((x + 2, y + 2, end - 2, y + 14), fill='#735459', outline='#51404d')
    for x, y in ((2, 4), (15, 4), (28, 7)):
        view.block((x, y, x + 2, y + 4), 0, 19, EDGE, WOOD)


def draw_armchair(view, damaged):
    base, back, arms, cushion = (
        ('#51404d', '#735459', '#765653', '#775e5d') if damaged
        else ('#344450', '#566760', '#637469', '#6e7c7d')
    )
    view.block((2, 3, 30, 30), 0, 6, base, '#30252a')
    view.block((7, 4, 25, 11), 6, 14, back, base)
    view.block((3, 8, 8, 26), 6, 10, arms, base)
    view.block((24, 8, 29, 26), 6, 10, arms, base)
    view.surface((9, 12, 23, 25), 6, cushion, DARK)
    if damaged:
        view.surface((10, 13, 14, 16), 6, '#94736a')
        view.surface((13, 15, 17, 17), 6, '#49323b')
        view.surface((16, 16, 19, 19), 6, '#49323b')
        view.surface((18, 18, 22, 20), 6, '#49323b')
    else:
        view.surface((10, 14, 22, 15), 6, '#a0a9a0')
        view.surface((10, 23, 22, 24), 6, '#53605f')
        view.surface((5, 11, 6, 24), 10, '#8a8f7a')
        view.surface((26, 11, 27, 24), 10, '#8a8f7a')


def damaged_furniture(key, view):
    if key == 'fallen_chair':
        view.block((9, 3, 21, 14), 0, 3, TEAL, WOOD)
        for y in (3, 10):
            view.block((3, y, 13, y + 2), 0, 2, EDGE, WOOD)
            view.block((18, y, 29, y + 2), 0, 2, EDGE, WOOD)
        view.surface((4, 3, 6, 12), 2, LITE)
    elif key == 'loose_top':
        view.block((2, 5, 30, 11), 0, 9, EDGE, WOOD)
        view.surface((4, 6, 28, 8), 9, LITE)
        view.block((7, 3, 10, 7), 0, 4, WOOD, DARK)
        view.block((23, 9, 26, 13), 0, 3, WOOD, DARK)


def small_prop(key, view, frame):
    if key == 'basin':
        view.oval((1, 3, 15, 14), 0, '#292a31')
        view.oval((1, 2, 15, 13), 2, IVORY, DARK)
        view.oval((3, 4, 13, 11), 2, TEAL if frame < 3 else '#574e4d')
        view.surface((5, 5, 10, 6), 2, METAL)
        return
    view.block((2, 3, 14, 14), 0, 3, LITE, WOOD)
    view.surface((3, 4, 13, 13), 3, '#3e3036', WOOD)
    if key == 'fuel':
        for x in (4, 7, 10):
            view.surface((x, 5, x + 2, 12), 4, EDGE, WOOD)
            view.surface((x, 10, x + 2, 12), 4, '#beaa89')
    elif key == 'photo_box':
        view.surface((4, 5, 10, 10), 3, IVORY)
        view.surface((5, 6, 9, 8), 3, TEAL)
        view.surface((8, 8, 12, 12), 3, METAL)
    elif not view.side:
        left, _, _, front = view.bounds((2, 3, 14, 14), 3)
        view.draw.line((left + 4, front + 2, left + 7, front + 2), fill=IVORY)


def storage_box(draw, x, y, w, h, colors, opened=False):
    shadow, face, lid = colors
    draw.polygon([(x,y+4),(x+3,y),(x+w-4,y),(x+w-1,y+4),
                  (x+w-1,y+h-1),(x,y+h-2)],fill=DARK)
    draw.polygon([(x+1,y+6),(x+w-5,y+5),(x+w-5,y+h-2),(x+1,y+h-3)],fill=face)
    draw.polygon([(x+w-5,y+5),(x+w-2,y+4),(x+w-2,y+h-2),(x+w-5,y+h-2)],fill=shadow)
    draw.polygon([(x+1,y+5),(x+4,y+1),(x+w-5,y+1),(x+w-2,y+4)],fill=lid)
    if opened:
        draw.polygon([(x+3,y+4),(x+5,y+2),(x+w-4,y+3),(x+w-5,y+5)],fill="#30262b")
        draw.polygon([(x+5,y+3),(x+6,y-2),(x+9,y-1),(x+10,y+4)],fill="#8d7e71")
    else:
        tape = x+w//2-2
        line(draw,[(tape,y+2),(tape,y+8)],"#ad9372",2)
    line(draw,[(x+3,y+h-5),(x+6,y+h-5)],"#beaa89")


def closet_stack(tall):
    height = 37 if tall else 21
    art, d = image((18,height))
    tan = ("#4e3935","#765545","#a7815d")
    umber = ("#483437","#654c43","#8b7056")
    gray = ("#4a454b","#665c56","#8d7b6d")
    d.ellipse((0,height-8,17,height-1),fill="#2a282e")
    storage_box(d,1,height-15,16,13,umber)
    storage_box(d,0,height-23 if tall else 2,14,10,tan,opened=not tall)
    if tall:
        storage_box(d,5,4,12,10,gray,opened=True)
        line(d,[(2,18),(3,28),(2,34)],"#8c684e",2)
    return art


def floor_debris(columns, rows):
    art, draw = image((columns * TILE, rows * TILE))
    layouts = {
        (1, 1): [("wood", 2, 4), ("chip", 3, 10), ("paper", 8, 8)],
        (1, 2): [("paper", 3, 3), ("chip", 10, 11), ("wood", 2, 17),
                 ("paper", 8, 24), ("chip", 3, 26)],
        (2, 1): [("wood", 2, 6), ("wood", 9, 9), ("chip", 15, 3),
                 ("paper", 21, 4), ("chip", 26, 10)],
        (2, 2): [("chip", 3, 4), ("wood", 9, 5), ("paper", 22, 6),
                 ("paper", 6, 14), ("wood", 15, 15), ("chip", 25, 20),
                 ("wood", 3, 23), ("paper", 18, 24)],
    }
    fragments = {
        "wood": (((0, 0), (8, 1), (10, 3), (8, 4), (1, 2)), "#786053", "#493a3a"),
        "paper": (((1, 0), (6, 1), (5, 6), (0, 5)), "#a08a75", "#61514c"),
        "chip": (((1, 0), (4, 2), (2, 3), (0, 2)), "#9a8974", "#66544e"),
    }
    for kind, x, y in layouts[columns, rows]:
        vertices, color, outline = fragments[kind]
        draw.polygon([(x + dx, y + dy) for dx, dy in vertices], fill=color, outline=outline)
    return art


def hanging_photo_line(columns, *, double=False):
    width = columns * TILE
    art, draw = image((width, TILE))
    if double:
        gap = 4
        rope_width = (width - gap) // 2
        draw_photo_rope(draw, 0, rope_width, columns // 2 + 1)
        draw_photo_rope(draw, rope_width + gap, rope_width, columns // 2)
    else:
        draw_photo_rope(draw, 0, width, columns + 1)
    return art


def draw_photo_rope(draw, left, width, photos):
    def cord_y(x):
        t = x / (width - 1)
        return 2 + round(14 * t * (1 - t))

    draw.line([(left + x, cord_y(x)) for x in range(width)], fill="#bd9584")
    draw.point([(left, cord_y(0)), (left + width - 1, cord_y(width - 1))], fill="#d89b85")
    for index in range(photos):
        x = round((index + 1) * width / (photos + 1))
        y = cord_y(x)
        x += left
        tilt = (-1, 1, 0)[index % 3]
        draw.polygon([(x - 3, y + 1), (x + 3, y + 1),
                      (x + 3 + tilt, y + 9), (x - 3 + tilt, y + 9)],
                     fill="#71474a", outline="#d6ad96")
        draw.line((x - 2 + tilt, y + 7, x + 2 + tilt, y + 7), fill="#a76c64")
        draw.point((x + tilt, y + 4), fill="#50313a")
        draw.line((x, y - 1, x, y + 2), fill="#d89b85")


def closet_web(size):
    art, d = image(size)
    w, h = size
    origin = (0,0)
    anchors = ((w-1,0),(w-3,h//4),(w*2//3,h*2//3),(w//3,h-2),(0,h-1))
    for anchor in anchors:
        line(d,[origin,anchor],"#9a9b91")
    for fraction in (.32,.57,.82):
        row = [(round(x*fraction),round(y*fraction)) for x,y in anchors]
        for (x,y),(xx,yy) in zip(row,row[1:]):
            middle = (max(0,(x+xx)//2-1),max(0,(y+yy)//2-1))
            line(d,[(x,y),middle,(xx,yy)],"#797d78")
    d.point((w//3,h//3),fill="#b1aa9b")
    return art


def covered_screen(view):
    shade, fabric, hem = "#403646", "#665663", "#978078"
    for left, y in ((1, 2), (17, 5), (33, 2)):
        view.block((left + 1, y + 2, left + 3, y + 8), 0, 6, WOOD, DARK)
        view.block((left + 11, y + 2, left + 13, y + 8), 0, 6, WOOD, DARK)
        view.block((left, y, left + 14, y + 7), 5, 33, hem, shade if left == 17 else fabric)
        l, _, r, front = view.bounds((left, y, left + 14, y + 7), 33)
        view.draw.line((l + 1, front + 1, r - 1, front + 1), fill=hem)
        view.draw.line((l + 2, front + 6, l + 2, front + 25), fill=shade)
        view.draw.line((r - 1, front + 4, r - 1, front + 22), fill=hem)


def umbrella_stand(view):
    brass, highlight = "#8b6655", "#bea37a"
    view.block((3, 4, 13, 14), 0, 13, brass, "#60464a")
    view.oval((4, 5, 12, 12), 13, "#3b323d", brass)
    l, _, r, front = view.bounds((3, 4, 13, 14), 13)
    view.draw.line((l + 1, front + 2, r - 1, front + 2), fill=highlight)
    view.draw.line((l + 1, front + 10, r - 1, front + 10), fill=brass)
    x, y = view.bounds((6, 8, 7, 9), 13)[:2]
    drift = -2 if view.side else 3
    view.draw.line((x, y, x + drift, y - 10), fill="#ac835c")
    view.draw.arc((x + drift, y - 13, x + drift + 4, y - 8), 180, 328, fill="#ccac7e")
    x, y = view.bounds((10, 10, 11, 11), 13)[:2]
    view.draw.polygon([(x-2, y-9), (x, y-11), (x+2, y-8), (x+1, y+1), (x-1, y+1)],
                      fill="#505964", outline="#32313b")


def travel_case(view):
    view.block((1, 1, 31, 15), 0, 8, "#825744", "#5a3940")
    view.surface((2, 3, 30, 13), 8, "#8a604a")
    for left in (5, 24):
        view.surface((left, 2, left + 3, 14), 8, "#53414a")
    if not view.side:
        for x in (9, 22):
            left, y, _, _ = view.bounds((x, 14, x + 1, 15), 8)
            view.draw.rectangle((left, y, left + 2, y + 3), fill="#b28b60")
    else:
        left, y, right, _ = view.bounds((0, 5, 2, 11), 7)
        view.draw.line((left, y, right, y), fill="#b28b60")
    l, _, r, front = view.bounds((1, 1, 31, 15), 8)
    view.draw.line((l + 1, front + 3, r - 1, front + 3), fill="#30262f")


def tall_supply_cabinet(view):
    view.block((2, 1, 30, 15), 0, 44, "#6e4b40", "#4d343b")
    view.block((1, 0, 31, 16), 43, 47, "#8c634b", "#674640")
    l, _, r, top = view.bounds((2, 1, 30, 15), 43)
    d = view.draw
    if view.side:
        d.rectangle((l + 2, top + 5, r - 2, top + 38), outline="#765246")
        d.line((l + 3, top + 6, l + 3, top + 36), fill="#614344")
    else:
        for left, right in ((l + 2, (l + r)//2 - 1), ((l + r)//2 + 1, r - 2)):
            panel(d, (left, top + 3, right, top + 36))
        d.rectangle((l + 11, top + 18, l + 12, top + 21), fill="#ac8a67")
        d.rectangle((l + 15, top + 18, l + 16, top + 21), fill="#ac8a67")
    d.line((l + 1, top + 39, r - 1, top + 39), fill="#8a614c")


def standing_coat_rack(view):
    for x in (4, 27):
        view.block((x - 3, 3, x + 4, 15), 0, 3, "#795748", "#51373b")
        view.block((x, 6, x + 2, 9), 2, 42, "#916b53", "#63474a")
    view.block((3, 6, 30, 9), 40, 43, "#a07857", "#684a48")
    for x, fabric, fold, length in ((12, "#485763", "#697b7d", 24), (21, "#704c58", "#936269", 17)):
        a, b = view.bounds((x, 7, x + 1, 8), 41)[:2]
        view.draw.line([(a, b), (a + 2, b + 3), (a - 2, b + 4)], fill="#b69375")
        view.draw.polygon([(a-3,b+5),(a+2,b+4),(a+4,b+8),(a+3,b+length),
                           (a-3,b+length+1),(a-5,b+9)], fill=fabric, outline=DARK)
        view.draw.line((a, b+7, a, b+length-2), fill=fold)


STANDALONE_FURNITURE_ART = {
    "covered_screen": covered_screen,
    "umbrella_stand": umbrella_stand,
    "travel_case": travel_case,
    "tall_supply_cabinet": tall_supply_cabinet,
    "standing_coat_rack": standing_coat_rack,
}


def draw_furniture(key, side=False, frame=0):
    spec = FURNITURE[key]
    width, depth = spec.floor(side)
    w, h = width * TILE, depth * TILE + spec.rise
    art, draw = image((w, h))
    disappears_at = {
        "drawer": 5, "loose_top": 6, "armchair": 7,
        "basin": 7, "fallen_chair": 8,
    }
    if frame >= disappears_at.get(key, spec.frames):
        return art

    view = FurnitureView(draw, spec, side)
    if key in ("sink", "counter", "pantry", "buffet"):
        cabinet(key, view, frame)
    elif key in ("bar_counter", "bar_corner", "bar_corner_reverse", "bar_service"):
        bar_cabinet(view, key)
    elif key == "bar_stool":
        bar_stool(view)
    elif key == "kitchen_sink":
        cabinet("sink", view, FURNITURE["sink"].frames - 1)
    elif key in ("stove", "stove_hoshi", "hob_base"):
        kitchen_range(key, view, frame)
    elif key in ("card_table", "workbench", "dining_table", "photo_bench", "prep_table"):
        table(key, view)
    elif key == "waiting_bench":
        waiting_bench(view)
    elif key == "archive_shelf":
        archive_shelf(view)
    elif key == "rolltop":
        rolltop_desk(view)
    elif key == "guest_book":
        guest_book_console(view)
    elif key == "card_index":
        card_index(view)
    elif key in ("floor_clock_narrow", "floor_clock_wide"):
        floor_clock(view)
    elif key in ("bed", "mari_bed", "single_bed"):
        draw_bed(key, view, frame)
    elif key == "floor_mattress":
        floor_mattress(view)
    elif key == "screen":
        screen(view)
    elif key == "chair":
        chair(view)
    elif key == "photo_desk":
        photo_desk(view)
    elif key in DARKROOM_FURNITURE_ART:
        DARKROOM_FURNITURE_ART[key](view)
    elif key in CEMETERY_OBJECTS:
        CEMETERY_OBJECTS[key][2](view)
    elif key in STANDALONE_FURNITURE_ART:
        STANDALONE_FURNITURE_ART[key](view)
    elif key in ("armchair", "lounge_chair"):
        draw_armchair(view, damaged=key == "armchair")
    elif key in ("fallen_chair", "loose_top"):
        damaged_furniture(key, view)
    else:
        small_prop(key, view, frame)

    if spec.state == "kitchen_pile" and frame > 0:
        rng = Random(frame + sum(ord(c) for c in key))
        for _ in range(frame):
            x, y = rng.randrange(2, w - 2), rng.randrange(4, h - 2)
            if art.getpixel((x, y))[3]:
                draw.point((x, y), fill="#9a7f6d")
    return art
