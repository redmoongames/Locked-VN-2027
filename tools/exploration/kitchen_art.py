"""Kitchen tiles and orthographic sprites on the exploration grid."""

from mari_wing_art import Furniture, FurnitureView, TILE, image

INK = "#29232a"
WALNUT = "#624237"
OAK = "#a36d49"
OAK_LIGHT = "#c8915e"
BRASS = "#ae8655"
CREAM = "#d6c6a9"
RED = "#a65b51"
RUST = "#815444"
IRON = "#414952"
STEEL = "#6b7d7e"
STEEL_LIGHT = "#9ca7a1"
ENAMEL = "#bfc5af"
OLIVE = "#626a47"
HERB = "#8f9a5c"
GLASS = "#344950"

THEMES = (
    ("Чай у конфорки", ("#45403d", "#625954", "#786e62", "#908171", "#a5957c", "#705943")),
    ("Служебная кухня", ("#3c4444", "#626965", "#7d867e", "#a5ac9e", "#c5c6ae", "#7a7064")),
    ("После протечки", ("#36454b", "#586e6b", "#718984", "#879c8f", "#acb39f", "#486268")),
    ("Ночная кухня", ("#2b2c39", "#3f4353", "#52596b", "#626b7d", "#788494", "#474353")),
    ("Мелисса из парника", ("#373d34", "#525b45", "#687357", "#828a67", "#a1a781", "#6a654c")),
)


def kitchen_tiles():
    """Give each concept a complete 8-tile material row in the same order."""
    for theme, colors in THEMES:
        grout, base, mid, light, glaze, stain = colors
        for variant, name in enumerate(("Кафель А", "Кафель Б", "Кафель с пятнами", "Кафель с трещиной")):
            art, d = image((TILE, TILE))
            d.rectangle((0, 0, 15, 15), fill=grout)
            d.rectangle((1, 1, 14, 14), fill=base if variant != 1 else mid)
            d.line((2, 1, 13, 1), fill=glaze if variant == 1 else mid)
            d.line((1, 2, 1, 12), fill=light if variant == 1 else mid)
            d.line((2, 14, 14, 14), fill=grout)
            d.point(((3 + variant, 5), (10, 4 + variant), (5, 11), (12, 12)), fill=light)
            if variant == 2:
                d.polygon(((2, 8), (5, 7), (7, 8), (10, 7), (13, 9), (12, 12), (7, 13), (3, 11)), fill=stain)
                d.line((4, 9, 7, 9), fill=mid)
                d.point((10, 11), fill=light)
            if variant == 3:
                d.line(((6, 1), (6, 5), (9, 8), (8, 11), (10, 14)), fill=grout)
                d.line(((9, 8), (12, 8), (14, 10)), fill=grout)
                d.point(((7, 5), (9, 11), (13, 8)), fill=light)
            yield f"{theme} · {name}", art

        art, d = image((TILE, TILE))
        d.rectangle((0, 0, 15, 15), fill=base)
        for y, joint in ((1, 5), (6, 11), (11, 5)):
            d.line((0, y - 1, 15, y - 1), fill=grout)
            d.line((0, y, 15, y), fill=mid)
            d.line((joint, y, joint, min(y + 3, 15)), fill=grout)
            d.point((joint + 1, y + 1), fill=light)
        if theme == "После протечки":
            d.line(((3, 0), (3, 4), (4, 5), (4, 12)), fill=stain, width=2)
            d.line((9, 0, 9, 8), fill=stain)
            d.line((12, 4, 12, 15), fill=grout)
        yield f"{theme} · Верхний ряд стены", art

        art, d = image((TILE, TILE))
        d.rectangle((0, 0, 15, 15), fill=base)
        d.rectangle((0, 3, 15, 13), fill=light)
        d.line((0, 2, 15, 2), fill=grout)
        d.line((0, 3, 15, 3), fill=glaze)
        d.line((7, 4, 7, 13), fill=mid)
        d.line((0, 9, 15, 9), fill=mid)
        d.line((0, 13, 15, 13), fill=stain)
        d.line((0, 14, 15, 14), fill=grout)
        d.point(((3, 6), (11, 6), (4, 11), (13, 12)), fill=mid)
        if theme == "После протечки":
            d.polygon(((2, 4), (6, 4), (5, 6), (7, 9), (6, 11), (4, 10), (3, 8)), fill=stain)
            d.line(((3, 5), (4, 8), (6, 9)), fill=mid)
        yield f"{theme} · Нижний ряд стены с фартуком", art

        art, d = image((TILE, TILE))
        d.rectangle((0, 0, 15, 15), fill=grout)
        d.rectangle((5, 0, 11, 15), fill=base)
        d.line((5, 0, 5, 15), fill=light)
        d.line((10, 0, 10, 15), fill=mid)
        d.line((6, 7, 9, 7), fill=grout)
        d.line((6, 15, 9, 15), fill=grout)
        yield f"{theme} · Боковая стена", art

        art, d = image((TILE, TILE))
        d.rectangle((0, 0, 15, 15), fill=grout)
        d.rectangle((0, 5, 15, 10), fill=base)
        d.line((0, 5, 15, 5), fill=light)
        d.line((0, 10, 15, 10), fill=stain)
        d.line((7, 6, 7, 9), fill=grout)
        yield f"{theme} · Верхняя кромка стены", art


def legs(v, height, ink=WALNUT):
    for x in (3, v.width - 6):
        for y in (3, v.depth - 6):
            v.block((x, y, x + 3, y + 3), 0, height, OAK, ink)


def table(v, height, top=OAK, apron=WALNUT, edge=OAK_LIGHT):
    legs(v, height - 2, apron)
    v.block((1, 1, v.width - 1, v.depth - 1), height - 4, height, top, apron)
    v.surface((3, 2, v.width - 3, 3), height, edge)
    v.surface((3, v.depth - 4, v.width - 3, v.depth - 3), height, apron)


def crockery(v, x, y, h, color=CREAM):
    v.oval((x, y, x + 6, y + 5), h - 1, WALNUT)
    v.oval((x + 4, y + 1, x + 8, y + 4), h, color, INK)
    v.oval((x, y, x + 6, y + 5), h, color, INK)
    v.oval((x + 2, y + 1, x + 4, y + 3), h, RUST)


def tea_table(v):
    table(v, 18)
    v.surface((12, 3, 20, 29), 18, RED)
    for y in (5, 10, 15, 20, 25):
        v.surface((13, y, 15, y + 2), 18, CREAM)
        v.surface((17, y + 2, 19, y + 4), 18, "#c18368")
    crockery(v, 4, 17, 20)
    crockery(v, 21, 21, 20, STEEL_LIGHT)
    v.oval((14, 7, 19, 12), 19, WALNUT)
    v.block((14, 7, 19, 12), 18, 27, RED, RUST)
    v.oval((15, 7, 18, 11), 29, STEEL_LIGHT, IRON)
    v.surface((15, 8, 16, 11), 27, "#d08b75")


def stool(v):
    legs(v, 10)
    v.block((4, 10, 12, 12), 4, 6, BRASS, WALNUT)
    v.oval((1, 2, 15, 14), 11, WALNUT, INK)
    v.oval((1, 2, 15, 14), 13, OAK, INK)
    v.oval((3, 4, 13, 12), 13, OAK_LIGHT)
    seam = (4, 6, 12, 7) if v.side else (4, 5, 12, 6)
    v.surface(seam, 13, OAK)


def firewood(v):
    if v.side:
        v.block((2, 12, 14, 14), 0, 7, OAK, WALNUT)
    else:
        v.block((1, 2, 15, 14), 0, 5, WALNUT, OAK)
    for x, y, z in ((3, 3, 8), (7, 4, 9), (10, 3, 8), (5, 7, 10)):
        v.block((x, y, x + 3, y + 6), 4, z, RUST, WALNUT)
        v.surface((x, y + 5, x + 3, y + 6), z, BRASS)
        v.surface((x + 1, y + 2, x + 2, y + 4), z, OAK)
    v.block((1, 12, 15, 14), 0, 6, OAK_LIGHT, WALNUT)
    v.block((1, 2, 3, 13), 0, 7, OAK_LIGHT, OAK)


def drawer_faces(v, plan, height, count, fill=WALNUT):
    left, _, right, front = v.bounds(plan, height)
    if v.side:
        v.draw.rectangle((left + 3, front + 4, right - 3, front + 12), fill=fill, outline=INK)
        v.draw.line((left + 4, front + 5, right - 4, front + 5), fill=OAK)
        return
    step = (right - left) // count
    for i in range(count):
        x = left + 2 + i * step
        r = min(right - 2, x + step - 2)
        v.draw.rectangle((x, front + 3, r, front + 12), fill=fill, outline=INK)
        v.draw.line((x + 1, front + 4, r - 1, front + 4), fill=OAK)
        middle = (x + r) // 2
        v.draw.line((middle - 1, front + 7, middle + 1, front + 7), fill=BRASS)


def island(v):
    plan = (3, 3, 45, 28)
    legs(v, 5, OLIVE)
    v.block(plan, 3, 18, OLIVE, "#4c5141")
    drawer_faces(v, plan, 18, 3, OLIVE)
    v.block((1, 1, 47, 31), 17, 21, ENAMEL, STEEL)
    v.surface((2, 2, 46, 3), 21, CREAM)
    v.surface((23, 5, 41, 17), 21, OAK_LIGHT, WALNUT)
    v.surface((28, 12, 38, 14), 22, STEEL_LIGHT)
    v.surface((36, 12, 40, 14), 22, WALNUT)
    v.oval((6, 6, 18, 16), 24, STEEL_LIGHT, IRON)
    v.oval((8, 8, 16, 14), 24, OLIVE)
    for x, y in ((9, 10), (12, 11), (14, 10)):
        v.surface((x, y, x + 2, y + 1), 24, HERB)
    v.surface((7, 22, 16, 29), 21, CREAM)
    v.surface((8, 23, 15, 24), 21, RED)


def jars(v, x, y, z, color=STEEL):
    v.block((x, y, x + 4, y + 5), z, z + 6, BRASS, color)
    v.surface((x, y, x + 4, y + 4), z + 6, CREAM)


def shelf(v, metal=False):
    frame, edge, shelf_color = (IRON, STEEL_LIGHT, STEEL) if metal else (WALNUT, OAK_LIGHT, OAK)
    for x in (2, 27):
        for y in (2, 12):
            v.block((x, y, x + 3, y + 2), 0, 36, edge, frame)
    for height in (5, 16, 27):
        v.block((2, 2, 30, 14), height - 2, height, shelf_color, frame)
        if metal:
            v.oval((8, 4, 21, 12), height + 5, ENAMEL, IRON)
            v.oval((10, 5, 19, 10), height + 5, STEEL_LIGHT)
            v.block((9, 5, 20, 11), height + 1, height + 4, ENAMEL, STEEL)
        else:
            for x, color in ((6, OLIVE), (13, RED), (22, "#696152")):
                jars(v, x, 5, height, color)
    v.block((1, 2, 4, 14), 0, 37, edge, frame)
    v.block((28, 2, 31, 14), 0, 37, edge, frame)
    v.block((1, 1, 31, 15), 35, 38, edge, frame)
    v.surface((3, 3, 29, 13), 38, shelf_color, frame)
    v.surface((4, 4, 27, 5), 38, edge)
    if v.side:
        left, _, right, near = v.bounds((1, 1, 31, 15), 38)
        for offset in (9, 20, 31):
            v.draw.line((left + 2, near + offset, right - 2, near + offset), fill=edge)
            v.draw.point((right - 3, near + offset + 1), fill=BRASS if not metal else STEEL_LIGHT)


def crates(v):
    for left, y, top, color in ((2, 2, 10, OAK), (18, 3, 8, WALNUT)):
        plan = (left, y, left + 12, 14)
        v.block(plan, 0, top, color, WALNUT)
        v.surface((left + 1, y + 1, left + 11, 13), top, INK)
        for x, j in ((left + 2, y + 2), (left + 6, y + 2), (left + 4, y + 6)):
            v.oval((x, j, x + 4, j + 4), top, OAK_LIGHT if left < 10 else HERB, RUST)
        lx, _, right, near = v.bounds(plan, top)
        for dy in (2, 5):
            v.draw.line((lx + 1, near + dy, right - 1, near + dy), fill=OAK)
        v.draw.point((right - 2, near + 3), fill=BRASS)


def repair_bench(v):
    table(v, 15, "#7b7971", "#494747", "#a39d8b")
    v.surface((18, 2, 25, 14), 15, ENAMEL)
    v.surface((20, 3, 21, 13), 15, RED)
    v.surface((22, 3, 23, 13), 15, RUST)
    v.surface((6, 5, 14, 7), 15, STEEL_LIGHT)
    v.surface((5, 4, 8, 8), 15, IRON)
    v.surface((13, 5, 16, 7), 15, IRON)
    v.surface((8, 10, 12, 11), 15, WALNUT)


def bucket(v):
    v.oval((3, 5, 13, 14), 0, INK)
    v.block((3, 4, 13, 13), 1, 8, STEEL, IRON)
    v.oval((2, 3, 14, 14), 9, ENAMEL, IRON)
    v.oval((4, 5, 12, 12), 9, GLASS)
    v.surface((5, 6, 9, 7), 9, STEEL)
    left, back, right, near = v.bounds((2, 2, 14, 13), 11)
    start, end = (105, 300) if v.side else (185, 348)
    v.draw.arc((left + 1, back, right - 1, near + 2), start, end, fill=STEEL_LIGHT)
    v.draw.point((right - 1, near - 1), fill=RUST)


def cart(v):
    for x in (2, 12):
        for y in (3, 11):
            v.oval((x, y, x + 3, y + 3), 1, IRON, INK)
            v.block((x, y, x + 2, y + 2), 3, 16, BRASS, WALNUT)
    for height in (5, 14):
        v.block((1, 2, 15, 14), height - 2, height, OAK, WALNUT)
    v.oval((3, 4, 10, 11), 17, RUST, INK)
    v.oval((4, 5, 9, 10), 18, BRASS, WALNUT)
    v.oval((5, 6, 7, 8), 20, CREAM)
    v.oval((10, 7, 15, 13), 17, CREAM, WALNUT)
    v.surface((11, 10, 12, 14), 17, ENAMEL)
    v.block((12, 2, 14, 13), 18, 20, STEEL_LIGHT, IRON)


def cupboard(v, glass=True):
    height = 37 if glass else 42
    wood, edge, inset = ("#65443c", OAK, WALNUT) if glass else ("#666b49", "#96926a", OLIVE)
    plan = (1, 2, v.width - 1, v.depth - 2)
    v.block(plan, 0, height, wood, inset)
    v.block((0, 1, v.width, v.depth - 1), height - 4, height, edge, wood)
    v.surface((2, 3, v.width - 2, v.depth - 3), height, wood, inset)
    v.surface((3, 4, v.width - 3, 5), height, OAK_LIGHT if glass else HERB)
    for y in range(8, v.depth - 5, 6):
        x = 4 + y % 5
        v.surface((x, y, v.width - x, y + 1), height, edge)
    left, _, right, front = v.bounds(plan, height)
    d = v.draw
    if v.side:
        d.rectangle((left + 2, front + 6, right - 2, front + height - 7), fill=wood, outline=INK)
        d.line((left + 3, front + 8, left + 3, front + height - 9), fill=edge)
        d.line((right - 3, front + 8, right - 3, front + height - 9), fill=inset)
        d.point((left + 1, front + 17), fill=BRASS)
        return
    mid = (right + left) // 2
    for l, r in ((left + 3, mid - 1), (mid + 1, right - 3)):
        d.rectangle((l, front + 6, r, front + 24), fill=GLASS if glass else wood, outline=INK)
        d.line((l + 1, front + 7, r - 1, front + 7), fill=STEEL if glass else edge)
        if glass:
            d.line((l + 1, front + 15, r - 1, front + 15), fill=STEEL)
            for x in range(l + 2, r - 1, 5):
                d.rectangle((x, front + 11, x + 2, front + 14), fill=CREAM)
                d.rectangle((x, front + 19, x + 2, front + 22), fill=BRASS)
        d.point((r - 2, front + 19), fill=BRASS)
    for dy in (27, 33):
        d.rectangle((left + 2, front + dy, right - 2, front + dy + 4), fill=wood, outline=INK)
        d.line((mid - 2, front + dy + 2, mid + 2, front + dy + 2), fill=BRASS)


def herb_table(v):
    table(v, 17, "#9a764e", "#6a533d", "#c4a26a")
    v.block((3, 6, 10, 25), 3, 8, BRASS, WALNUT)
    v.block((22, 6, 29, 25), 3, 8, BRASS, WALNUT)
    v.surface((5, 5, 22, 24), 17, OAK_LIGHT, WALNUT)
    v.surface((7, 7, 20, 22), 17, OLIVE)
    for x, y in ((8, 9), (13, 10), (17, 12), (10, 14), (14, 17), (8, 19), (17, 19)):
        v.polygon(((x, y + 1), (x + 2, y - 1), (x + 3, y), (x + 1, y + 2)), 17, HERB)
    jars(v, 24, 9, 17, HERB)
    v.surface((24, 20, 28, 26), 17, CREAM)


FURNITURE_ART = (
    ("tea_table", "Стол на двоих", 2, 2, 30, tea_table),
    ("stool", "Деревянный табурет", 1, 1, 14, stool),
    ("firewood", "Ящик с дровами", 1, 1, 12, firewood),
    ("island", "Разделочный остров", 3, 2, 25, island),
    ("pantry", "Открытая полка для припасов", 2, 1, 39, shelf),
    ("crates", "Ящики для припасов", 2, 1, 11, crates),
    ("repair_bench", "Ремонтная лавка", 2, 1, 16, repair_bench),
    ("bucket", "Эмалированное ведро", 1, 1, 13, bucket),
    ("metal_rack", "Эмалированный стеллаж", 2, 1, 39, lambda v: shelf(v, metal=True)),
    ("cart", "Кухонная тележка", 1, 1, 21, cart),
    ("glazed_buffet", "Застеклённый буфет", 3, 2, 39, cupboard),
    ("herb_table", "Стол для разбора трав", 2, 2, 24, herb_table),
    ("herb_cupboard", "Шкаф для трав и припасов", 2, 1, 43, lambda v: cupboard(v, glass=False)),
)


def wall_rail(d, points, y):
    x0, x1 = points[0] - 3, points[-1] + 3
    d.rectangle((x0, y, x1, y + 2), fill=WALNUT, outline=INK)
    d.line((x0 + 1, y, x1 - 1, y), fill=BRASS)
    for x in points:
        d.line((x, y + 2, x, y + 6), fill=STEEL_LIGHT)


def cup_rail(d, side, w):
    points = (6, 9) if side else (7, 17, 27, 39)
    wall_rail(d, points, 2)
    for i, x in enumerate(points):
        color = (CREAM, RED, ENAMEL, BRASS)[i % 4]
        d.ellipse((x, 7 + i % 2, x + 4, 11 + i % 2), fill=color, outline=INK)
        d.rounded_rectangle((x - 3, 6 + i % 2, x + 2, 13 + i % 2), radius=1, fill=color, outline=INK)
        d.point((x - 2, 8 + i % 2), fill=CREAM)


def utensils(d, side, w):
    points = (6, 9) if side else (8, 17, 28, 38)
    wall_rail(d, points, 5)
    for i, x in enumerate(points):
        d.line((x, 10, x, 16 + i), fill=BRASS if i % 2 else STEEL_LIGHT)
        if i % 2:
            d.rectangle((x - 2, 17 + i, x + 2, 22 + i), fill=BRASS, outline=INK)
            d.line((x, 19 + i, x, 21 + i), fill=WALNUT)
        else:
            d.ellipse((x - 3, 15 + i, x + 3, 22 + i), fill=STEEL, outline=INK)
            d.line((x - 1, 17 + i, x + 1, 17 + i), fill=STEEL_LIGHT)


def service_shelf(d, side, w):
    d.rectangle((1, 13, w - 2, 16), fill=OAK, outline=INK)
    d.line((2, 13, w - 3, 13), fill=OAK_LIGHT)
    for x in (3, w - 5):
        d.polygon(((x, 16), (x + 3, 16), (x, 22)), fill=WALNUT, outline=INK)
    for x, y, r in (((4, 6, 6),) if side else ((5, 5, 10), (18, 4, 12), (34, 7, 8))):
        d.rounded_rectangle((x, y, x + r, 12), radius=2, fill=ENAMEL, outline=IRON)
        d.line((x + 1, y, x + r - 1, y), fill=CREAM)
        d.point((x + r // 2, y - 1), fill=BRASS)
    for x in ((8,) if side else (8, 18, 28, 38)):
        d.line((x, 18, x, 23), fill=STEEL)
        d.ellipse((x - 2, 22, x + 2, 27), fill=BRASS, outline=INK)


def patched_pipe(d, side, w):
    if side:
        d.rectangle((5, 2, 11, 12), fill=STEEL, outline=IRON)
        d.line((6, 3, 6, 11), fill=STEEL_LIGHT)
        bands = ((4, 4, 12, 6), (4, 8, 12, 10))
    else:
        d.rectangle((1, 5, w - 2, 10), fill=STEEL, outline=IRON)
        d.line((2, 6, w - 3, 6), fill=STEEL_LIGHT)
        bands = ((5, 3, 8, 12), (17, 4, 19, 11), (20, 4, 22, 11), (23, 4, 25, 11), (39, 3, 42, 12))
    for x, y, r, b in bands:
        d.rectangle((x, y, r, b), fill=RUST, outline=INK)
        d.line((x + 1, y + 1, r - 1, y + 1), fill=BRASS)
    d.point((8 if side else 23, 14), fill=STEEL_LIGHT)


def lamp(d, side, w, on=True):
    x = 7 if side else 15
    d.rounded_rectangle((2, 3, 6, 15), radius=1, fill=IRON, outline=INK)
    d.line(((5, 6), (x, 6), (x + 2, 10), (x + 2, 12)), fill=BRASS if on else RUST, width=2)
    d.polygon(((x, 11), (x + 4, 11), (x + 7, 17), (x - 3, 17)), fill=IRON, outline=INK)
    d.line((x - 2, 17, x + 6, 17), fill=BRASS if on else STEEL)
    d.ellipse((x, 16, x + 4, 21), fill="#e6a862" if on else "#6c6057", outline=RUST if on else INK)
    if on:
        d.line((x + 1, 18, x + 3, 18), fill="#ffe1a3")


def herb_rail(d, side, w):
    points = (6, 9) if side else (8, 17, 27, 38)
    wall_rail(d, points, 5)
    for i, x in enumerate(points):
        y = 10 + i % 2
        d.line((x, y, x - 1, 25 - i), fill=OLIVE, width=2)
        for dx, dy in ((-4, 7), (2, 8), (-3, 11), (2, 13), (-2, 15)):
            end = min(w - 1, x + dx)
            d.line((x, y + dy - 2, end, y + dy), fill=HERB)
            d.point((end, y + dy + 1), fill=OLIVE)
        d.line((x - 2, y + 3, x + 1, y + 3), fill=BRASS)


def towel_peg(d, side, w):
    if side:
        d.rectangle((3, 2, 6, 6), fill=WALNUT, outline=INK)
        d.line((5, 4, 11, 4), fill=BRASS, width=2)
        d.polygon(((9, 6), (11, 6), (11, 16), (13, 24), (9, 26),
                   (6, 24), (8, 14)), fill=ENAMEL, outline=RUST)
        d.line((9, 7, 9, 22), fill=CREAM)
        d.line((8, 21, 12, 22), fill=RED)
        return
    x = 7
    d.rectangle((x - 4, 2, x + 5, 6), fill=WALNUT, outline=INK)
    d.point((x + 2, 4), fill=BRASS)
    d.polygon(((x - 1, 5), (x + 3, 5), (x + 4, 23), (x + 2, 26),
               (x - 5, 24), (x - 3, 15)), fill=CREAM, outline=RUST)
    d.line((x, 8, x - 2, 23), fill=ENAMEL)
    d.line((x - 4, 21, x + 3, 22), fill=RED)
    d.line((x - 4, 23, x + 3, 24), fill=RED)


WALL_ART = (
    ("cup_rail", "Рейка с чашками", 3, 1, cup_rail),
    ("utensil_rail", "Рейка с половниками и лопатками", 3, 2, utensils),
    ("service_shelf", "Настенная полка с посудой", 3, 2, service_shelf),
    ("patched_pipe", "Труба с ремонтной латкой", 3, 1, patched_pipe),
    ("wall_lamp", "Кухонное бра", 2, 2, lamp),
    ("herb_rail", "Сушилка для трав", 3, 2, herb_rail),
    ("towel_peg", "Крючок с полотенцем", 1, 2, towel_peg),
)


def wet_patch(v):
    v.polygon(((2, 9), (7, 5), (13, 6), (18, 3), (24, 4), (29, 7), (30, 11),
               (25, 14), (17, 13), (12, 15), (5, 13)), 0, "#3d565b", "#526d70")
    v.polygon(((5, 9), (10, 7), (17, 8), (23, 6), (26, 7), (23, 11), (8, 12)), 0, "#4c6568")
    for x, y, length in ((8, 8, 5), (18, 7, 4), (22, 10, 3), (3, 12, 2)):
        v.surface((x, y, x + length, y + 1), 0, "#839b94")


def chips(v):
    for x, y, size, color in ((3, 5, 4, ENAMEL), (9, 4, 3, STEEL_LIGHT),
                              (10, 10, 4, ENAMEL), (5, 12, 2, RUST)):
        v.polygon(((x, y), (x + size, y + 1), (x + 2, y + 3), (x + 1, y + 2)), 0, color, IRON)


def mat(v):
    v.surface((1, 2, 31, 14), 0, IRON, INK)
    v.surface((3, 4, 29, 12), 0, "#53514c", BRASS)
    for x in range(5, 28, 3):
        v.surface((x, 5, x + 1, 11), 0, "#696553")


FLOOR_ART = (
    ("wet_patch", "Влажный след под трубой", 2, 1, wet_patch),
    ("ceramic_chips", "Рассыпанные черепки кафеля", 1, 1, chips),
    ("runner", "Коврик у рабочей линии", 2, 1, mat),
)


def floor_views(width, depth, rise, draw):
    # Pad the frame above the drawing so the footprint keeps its bottom anchor.
    frame_rise = ((rise + TILE - 1) // TILE) * TILE
    spec = Furniture("", width, depth, frame_rise)
    views = {}
    for facing, side in (("front", False), ("side", True)):
        columns, rows = spec.floor(side)
        art, pen = image((columns * TILE, rows * TILE + frame_rise))
        draw(FurnitureView(pen, spec, side))
        views[facing] = (art, (columns, rows))
    return views


def pendant_lamp(on):
    art, d = image((2*TILE, 2*TILE))
    d.rectangle((12, 3, 19, 5), fill=IRON, outline=INK)
    d.line((15, 5, 15, 14), fill=BRASS if on else RUST, width=2)
    d.polygon(((12, 13), (19, 13), (23, 18), (26, 22), (5, 22), (8, 18)),
              fill=IRON, outline=INK)
    d.line(((9, 18), (12, 15), (18, 15)), fill=STEEL)
    d.rectangle((7, 21, 24, 23), fill=BRASS if on else STEEL, outline=INK)
    d.ellipse((12, 22, 19, 27), fill="#e6a862" if on else "#6c6057", outline=RUST if on else INK)
    if on:
        d.line((13, 24, 18, 24), fill="#ffe1a3")
    return art


def sliding_cabinet():
    art, d = image((4*TILE, 4*TILE))
    d.polygon(((1, 25), (6, 21), (57, 21), (62, 25), (62, 58), (1, 58)),
              fill="#503634", outline=INK)
    d.rectangle((2, 25, 61, 29), fill=OAK, outline=INK)
    d.line((4, 25, 59, 25), fill=OAK_LIGHT)
    d.line((7, 22, 55, 22), fill=BRASS)
    for left, right in ((5, 30), (33, 58)):
        d.rectangle((left, 30, right, 52), fill=WALNUT, outline=INK)
        d.rectangle((left+3, 32, right-3, 49), fill="#513735", outline=RUST)
        d.rectangle((left+5, 34, right-5, 47), outline=INK)
        d.line((left+6, 35, right-6, 35), fill=OAK)
        for x, y, length in ((left+7, 37, 5), (left+11, 38, 7), (left+8, 42, 4)):
            d.line((x, y, x, y+length), fill=RUST)
    for x in (27, 35):
        d.rectangle((x, 39, x+1, 44), fill=BRASS)
        d.point((x, 39), fill=CREAM)
    d.rectangle((1, 53, 62, 58), fill="#463231", outline=INK)
    d.line((3, 54, 60, 54), fill=OAK)
    for x in (7, 51):
        d.rectangle((x, 57, x+5, 61), fill=STEEL, outline=INK)
        d.line((x+1, 59, x+4, 59), fill=BRASS)
    return art


def cabinet_floor_wear(width):
    art, d = image((width, TILE))
    for y, start in ((5, 5), (11, 12)):
        d.line((start, y, width-6, y), fill="#352a2b")
        for x in range(start, width-10, 13):
            end = min(x+10, width-5)
            d.line((x, y+1, end, y+1), fill="#a08968")
            d.line((x+2, y-1, end-2, y-1), fill="#705947")
            d.point((end, y+2), fill="#b29a76")
    for x in (4, 11, 19, width-17, width-10):
        d.line((x, 7, x+3, 6), fill="#796650")
    return art


def cabinet_wall_wear():
    art, d = image((4*TILE, 2*TILE))
    d.line(((3, 25), (3, 5), (6, 3), (57, 3), (60, 5), (60, 25)),
           fill="#8c7378")
    d.line(((5, 24), (5, 7), (8, 5), (55, 5), (58, 7), (58, 24)),
           fill="#463642")
    for y, seed in ((7, 0), (12, 3), (17, 1), (21, 6), (24, 4)):
        for x in range(7+seed, 57, 8):
            d.line((x, y, min(57,x+3+(x+y)%3), y), fill="#74616a" if y < 20 else "#57434b")
    d.line((4, 27, 59, 27), fill="#8c7378")
    return art


def kitchen_sprites():
    """Return generated artwork in the shared sprite catalog format."""
    furniture = {f"kitchen_{key}": (name, floor_views(w, d, rise, draw))
                 for key, name, w, d, rise, draw in FURNITURE_ART}
    floor = {f"kitchen_{key}": (name, floor_views(w, d, 0, draw))
             for key, name, w, d, draw in FLOOR_ART}
    wall = {}
    for key, name, width, height, draw in WALL_ART:
        views = {}
        for facing, columns in (("front", width), ("side", 1)):
            bounds = (columns * TILE, height * TILE)
            art, pen = image(bounds)
            draw(pen, facing == "side", bounds[0])
            views[facing] = (art, (columns, height))
            if key == "wall_lamp":
                art, pen = image(bounds)
                draw(pen, facing == "side", bounds[0], on=False)
                views[f"{facing}_off"] = (art, (columns, height))
        wall[f"kitchen_{key}"] = (name, views)
    hanging = {"kitchen_pendant": ("Подвесной светильник кухни", {
        "front": (pendant_lamp(True), (2, 2)),
        "front_off": (pendant_lamp(False), (2, 2)),
    })}
    return {"objects": furniture, "floor_objects": floor, "wall_objects": wall, "hanging_objects": hanging}
