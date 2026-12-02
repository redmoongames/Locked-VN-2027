"""Pixel art for the darkroom's floor props and workstations."""

from PIL import Image, ImageDraw


OUTLINE = "#27232c"
WALNUT = "#543940"
WOOD_EDGE = "#95655d"
METAL = "#878488"
ENAMEL = "#ada3a2"
WATER = "#47535e"
BURGUNDY = "#67414e"
PAPER = "#cbb29c"


def enlarger(view):
    for x, y in ((2, 2), (27, 2), (2, 12), (27, 12)):
        view.block((x, y, x + 3, y + 3), 0, 12, WOOD_EDGE, WALNUT)
    view.block((4, 3, 28, 13), 4, 6, WALNUT, OUTLINE)
    view.block((1, 1, 31, 16), 11, 14, WOOD_EDGE, WALNUT)
    view.surface((5, 5, 17, 14), 14, OUTLINE)
    view.surface((7, 7, 15, 13), 14, PAPER)
    view.block((20, 2, 27, 7), 14, 16, METAL, OUTLINE)
    view.block((22, 3, 25, 6), 16, 33, ENAMEL, METAL)
    view.block((10, 4, 24, 10), 26, 32, "#514651", OUTLINE)
    view.surface((11, 5, 19, 9), 32, BURGUNDY)
    view.block((10, 5, 17, 10), 23, 26, METAL, OUTLINE)


def rinse_sink(view):
    for x, y in ((3, 2), (26, 2), (3, 12), (26, 12)):
        view.block((x, y, x + 3, y + 3), 0, 12, METAL, "#463e47")
    view.block((1, 1, 31, 15), 9, 15, ENAMEL, METAL)
    view.surface((3, 3, 29, 13), 15, WATER, OUTLINE)
    view.surface((5, 5, 27, 11), 15, "#58656e")
    view.surface((5, 5, 25, 6), 15, "#77828a")
    view.oval((23, 7, 27, 11), 15, METAL, OUTLINE)
    view.block((14, 1, 17, 4), 15, 21, METAL, "#463e47")
    view.block((14, 3, 17, 7), 20, 22, ENAMEL, METAL)


def drying_cabinet(view):
    view.block((2, 2, 14, 14), 0, 3, OUTLINE, OUTLINE)
    body = (1, 1, 15, 15)
    view.block(body, 3, 32, METAL, "#514651")
    view.surface((2, 2, 14, 14), 32, "#9a9297")
    left, _, right, front = view.bounds(body, 32)
    if view.side:
        for y in range(front + 7, front + 14, 2):
            view.draw.line((left + 3, y, right - 3, y), fill=OUTLINE)
        view.draw.line((right - 1, front + 2, right - 1, front + 26), fill=METAL)
    else:
        view.draw.rectangle((left + 2, front + 3, right - 3, front + 21), fill=OUTLINE, outline=METAL)
        view.draw.line((left + 3, front + 6, right - 4, front + 6), fill=ENAMEL)
        for x, length in ((left + 4, 9), (left + 7, 12), (left + 9, 8)):
            view.draw.line((x, front + 7, x, front + 7 + length), fill=BURGUNDY)
            view.draw.point((x, front + 9), fill=METAL)
        view.draw.line((right - 1, front + 10, right - 1, front + 15), fill=ENAMEL)
    view.draw.line((left + 2, front + 25, right - 2, front + 25), fill=OUTLINE)


def tray_cart(view):
    for x, y in ((2, 2), (11, 2), (2, 11), (11, 11)):
        view.oval((x, y, x + 3, y + 3), 1, OUTLINE)
        view.block((x + 1, y + 1, x + 3, y + 3), 1, 13, METAL, "#463e47")
    view.block((1, 2, 15, 14), 3, 6, METAL, OUTLINE)
    view.surface((4, 4, 12, 12), 6, BURGUNDY)
    view.block((1, 1, 15, 14), 11, 14, "#9b7277", BURGUNDY)
    view.surface((3, 3, 13, 12), 14, "#573741", OUTLINE)
    view.surface((5, 5, 11, 10), 14, PAPER)
    view.surface((6, 6, 10, 9), 14, BURGUNDY)
    view.block((3, 14, 13, 16), 13, 16, ENAMEL, METAL)


def rubber_mat(draw):
    draw.rounded_rectangle((1, 1, 14, 30), radius=2, fill="#392f3d", outline=OUTLINE)
    draw.rectangle((3, 3, 12, 28), outline="#6b5060")
    for y in range(5, 28, 2):
        draw.line((4, y, 11, y), fill="#534555")
    draw.line((3, 26, 12, 26), fill="#7e5968")


def drain(draw):
    draw.rounded_rectangle((1, 2, 14, 13), radius=2, fill=METAL, outline=OUTLINE)
    draw.rectangle((3, 4, 12, 11), fill=OUTLINE)
    for x in (4, 7, 10):
        draw.line((x, 4, x, 11), fill="#a69a9d")
        draw.point((x, 5), fill=ENAMEL)
    draw.point([(2, 5), (13, 10)], fill=ENAMEL)


def loose_prints(draw):
    draw.polygon(((2, 6), (8, 4), (10, 10), (4, 12)), fill="#b08c7d", outline=OUTLINE)
    draw.polygon(((7, 3), (13, 2), (14, 9), (8, 10)), fill=PAPER)
    draw.polygon(((8, 4), (12, 3), (13, 7), (9, 8)), fill=BURGUNDY)
    draw.point((11, 5), fill="#a47870")
    draw.polygon(((5, 10), (11, 11), (10, 14), (4, 13)), fill="#a47775", outline=OUTLINE)


def chemical_spill(draw):
    draw.polygon(((2, 7), (6, 5), (11, 5), (14, 2), (20, 3), (23, 6), (28, 7),
                  (26, 11), (21, 12), (16, 10), (10, 12), (5, 11), (2, 9)),
                 fill="#46535e", outline="#383e4c")
    draw.line((5, 8, 9, 7, 13, 7), fill="#897f8d")
    draw.line((17, 4, 20, 5, 22, 7), fill="#a598a0")
    draw.point([(3, 5), (29, 10), (27, 5), (9, 14)], fill="#736b7a")


DARKROOM_FURNITURE_ART = {
    "darkroom_enlarger": enlarger,
    "darkroom_rinse_sink": rinse_sink,
    "darkroom_drying_cabinet": drying_cabinet,
    "darkroom_tray_cart": tray_cart,
}

DARKROOM_FLOOR_OBJECTS = {
    "darkroom_rubber_mat": ("Резиновая дорожка", 1, 2, rubber_mat),
    "darkroom_drain": ("Решётка слива", 1, 1, drain),
    "darkroom_loose_prints": ("Снимки на полу", 1, 1, loose_prints),
    "darkroom_chemical_spill": ("Пролитый раствор", 2, 1, chemical_spill),
}


def draw_floor_object(draw_item, size):
    art = Image.new("RGBA", size)
    draw_item(ImageDraw.Draw(art))
    return art
