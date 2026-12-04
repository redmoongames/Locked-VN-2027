"""Grid-aligned scenery for the cemetery."""

from functools import partial
from random import Random

from PIL import Image, ImageDraw


OUTLINE = "#263033"
SHADOW = "#39484a"
STONE = "#687576"
EDGE = "#a0aaa4"
MOSS = "#526956"
LEAF = "#76886c"
PETAL = "#ac8285"


def mossy_marker(view):
    view.block((1, 2, 15, 15), 0, 3, STONE, SHADOW)
    view.block((3, 5, 13, 11), 3, 15, STONE, SHADOW)
    view.block((4, 5, 12, 11), 15, 17, STONE, SHADOW)
    view.block((6, 6, 10, 10), 17, 18, EDGE, STONE)
    left, _, right, front = view.bounds((3, 5, 13, 11), 15)
    if not view.side:
        view.draw.line((left + 2, front + 1, right - 2, front + 1), fill=EDGE)
        for i, size in enumerate((5, 4, 3)):
            view.draw.line((left+2, front+4+i*2, left+size, front+4+i*2), fill=OUTLINE)
    view.draw.line([(left+1, front+9), (left+2, front+8), (left+4, front+9),
                    (left+4, front+11)], fill=MOSS)
    view.surface((9, 10, 13, 13), 3, MOSS)
    view.surface((10, 11, 12, 12), 3, LEAF)


def grave_slab(view):
    view.block((1, 1, 15, 31), 0, 3, SHADOW, OUTLINE)
    view.block((2, 2, 14, 30), 3, 7, STONE, SHADOW)
    view.surface((3, 3, 13, 29), 7, STONE, EDGE)
    view.surface((5, 6, 11, 13), 7, SHADOW, OUTLINE)
    view.surface((6, 8, 10, 9), 7, EDGE)
    view.surface((6, 10, 9, 11), 7, EDGE)
    view.polygon(((3, 22), (8, 24), (6, 26), (10, 29), (6, 28), (5, 25)), 7, SHADOW)
    view.polygon(((3, 27), (6, 26), (7, 29), (3, 29)), 7, MOSS)


def stele(view, left, right, back, base, shape, stone=STONE, edge=EDGE):
    thickness = 6
    plan = (left, back, right, back+thickness)
    l, _, r, foot = view.bounds(plan, base)
    center = (l + r) // 2
    if view.side:
        height = {"cross": 24, "arch": 18, "broken": 16, "square": 11}[shape]
        view.block(plan, base, base+height-2, stone, SHADOW)
        view.block((left+1, back+1, right-1, back+thickness-1), base+height-2,
                   base+height, edge, stone)
        view.draw.line((l+1, foot-height+4, l+1, foot-2), fill=stone)
        view.draw.point((l+2, foot-2), fill=LEAF)
        return

    crowns = {
        "arch": ((l, 11), (l+1, 15), (l+2, 17), (l+3, 18), (r-2, 18), (r-1, 16), (r, 13)),
        "broken": ((l, 15), (l+2, 17), (center+1, 17), (center, 14), (center+3, 13),
                   (center+4, 16), (r, 14)),
        "square": ((l, 10), (l+1, 11), (r-1, 11), (r, 10)),
    }
    if shape == "cross":
        contour = ((center-2, 0), (center-2, 13), (l, 13), (l, 17),
                   (center-2, 17), (center-2, 23), (center+2, 23), (center+2, 17),
                   (r, 17), (r, 13), (center+2, 13), (center+2, 0))
    else:
        contour = ((l, 0), *crowns[shape], (r, 0))
    for offset in range(thickness-1, 0, -1):
        view.draw.polygon([(x, foot-z-offset) for x, z in contour], fill=edge, outline=OUTLINE)
    view.draw.polygon([(x, foot-z) for x, z in contour], fill=stone, outline=OUTLINE)
    if shape == "cross":
        view.draw.line((l+1, foot-16, r-1, foot-16), fill=edge)
        view.draw.line((center-1, foot-21, center-1, foot-3), fill=edge)
    else:
        for height, inset in ((7, 2), (5, 2), (3, 3)):
            view.draw.line((l+inset, foot-height, r-inset, foot-height), fill=SHADOW)
        if shape == "broken":
            view.draw.line(((center, foot-14), (center-2, foot-10),
                            (center+1, foot-8), (center-1, foot-4)), fill=OUTLINE)
        view.draw.line((l+1, foot-2, l+2, foot-2), fill=MOSS)


def grave_bed(view):
    width, depth = view.width, view.depth
    view.block((1, 1, width-1, depth-1), 0, 3, STONE, OUTLINE)
    view.block((2, 2, width-2, depth-2), 3, 6, EDGE, SHADOW)
    view.block((4, 4, width-4, depth-4), 3, 6, "#574741", "#3a312f")
    view.polygon(((4, depth-8), (7, depth-7), (9, depth-5), (4, depth-5)), 6, MOSS)
    view.surface((width-6, depth-6, width-4, depth-5), 6, LEAF)
    if depth > 16:
        for x, y in ((width//3, 18), (width*2//3, depth-9), (width//2, depth-16)):
            view.polygon(((x-2, y), (x, y-1), (x+2, y-1), (x+3, y+1), (x, y+1)), 6, "#695348")
        for y in range(17, depth-5, 16):
            view.surface((2, y, 4, y+1), 6, SHADOW)
            view.surface((width-4, y, width-2, y+1), 6, SHADOW)
    soil = Random(width*depth)
    for _ in range((width-8)*(depth-8)//19):
        x, y = soil.randrange(5, width-5), soil.randrange(5, depth-5)
        color = soil.choice(("#806857", "#6a5449", "#463a36", "#937a63"))
        view.surface((x, y, x+1, y+1), 6, color)


def grave(view, shape):
    width, depth = view.width, view.depth
    grave_bed(view)
    head_depth = 11 if depth == 16 else 14
    if shape == "double":
        # Draw the farther marker first when the row faces sideways.
        for left, right in ((width//2+1, width-4), (4, width//2-1)):
            view.block((left-1, 3, right+1, head_depth), 6, 8, STONE, SHADOW)
            stele(view, left, right, 4, 8, "arch")
    else:
        inset = {"cross": 2, "square": 3, "arch": 4, "broken": 7}[shape]
        view.block((inset-1, 3, width-inset+1, head_depth), 6, 8, STONE, SHADOW)
        stele(view, inset, width-inset, 4, 8, shape)


def obelisk_shaft(view, x, y, base):
    shaft = (x-4, y-3, x+4, y+3)
    view.block(shaft, base, base+23, STONE, SHADOW)
    left, _, right, front = view.bounds(shaft, base+23)
    view.draw.line((left+1, front+1, left+1, front+21), fill=EDGE)
    if not view.side:
        view.draw.line(((right-1, front+7), (right-3, front+9),
                        (right-2, front+12), (right-4, front+16)), fill=OUTLINE)
    view.block((x-3, y-2, x+3, y+2), base+23, base+26, STONE, SHADOW)
    view.block((x-1, y-1, x+1, y+1), base+26, base+29, EDGE, STONE)


def monument(view):
    view.block((1, 1, 31, 31), 0, 4, STONE, OUTLINE)
    view.block((4, 4, 28, 28), 4, 8, EDGE, SHADOW)
    view.block((9, 9, 23, 23), 8, 12, STONE, SHADOW)
    obelisk_shaft(view, 16, 16, 12)
    view.polygon(((5, 18), (8, 19), (7, 22), (10, 24), (5, 25)), 8, MOSS)
    view.surface((6, 22, 8, 23), 8, LEAF)
    view.surface((23, 24, 26, 26), 8, MOSS)


def arcade_grave(view):
    grave_bed(view)
    view.block((5, 3, 43, 14), 6, 9, STONE, SHADOW)
    view.block((17, 4, 31, 13), 9, 12, EDGE, STONE)
    for left, right, back, base in ((33, 41, 5, 9), (18, 30, 5, 12), (7, 15, 5, 9)):
        stele(view, left, right, back, base, "arch", "#808685", "#b2b4a5")
    for x in (8, 21, 34):
        view.oval((x, 22, x+5, 27), 6, MOSS)
        view.oval((x+1, 23, x+4, 26), 6, "#a17c81")


def cross_pair_grave(view):
    grave_bed(view)
    view.block((22, 5, 26, 29), 6, 9, "#7b857f", SHADOW)
    view.surface((23, 11, 25, 27), 9, "#969d91")
    for x in (32, 8):
        view.block((x-3, 3, x+11, 14), 6, 10, "#9a9d8c", SHADOW)
        stele(view, x, x+8, 5, 10, "cross", "#969587", "#c5bd9e")
        view.block((x+1, 23, x+7, 27), 6, 8, "#8a9186", SHADOW)


def sarcophagus_grave(view):
    view.block((1, 1, 47, 31), 0, 4, STONE, OUTLINE)
    view.block((4, 3, 44, 29), 4, 7, "#989687", SHADOW)
    view.block((7, 5, 41, 27), 7, 13, "#7e8782", "#525c5a")
    view.block((6, 4, 42, 28), 13, 16, EDGE, STONE)
    outline = ((8, 10), (13, 6), (35, 6), (39, 10), (39, 22), (35, 26), (13, 26), (8, 22))
    view.polygon(outline, 16, "#7c8681", SHADOW)
    view.oval((18, 11, 30, 21), 17, "#515c5b", EDGE)
    view.surface((23, 12, 25, 20), 17, EDGE)
    view.surface((20, 14, 28, 16), 17, EDGE)
    for x, y in ((9, 7), (36, 7), (9, 23), (36, 23)):
        view.surface((x, y, x+2, y+2), 16, MOSS)


def ruined_grave(view):
    grave_bed(view)
    view.block((7, 3, 40, 14), 6, 9, "#78827b", SHADOW)
    stele(view, 10, 36, 5, 9, "broken", "#777982", "#a9a7a4")
    fragment = ((15, 20), (22, 15), (30, 16), (37, 22), (31, 27), (24, 24), (20, 27))
    view.polygon(fragment, 6, OUTLINE)
    view.polygon(fragment, 8, "#666c71", OUTLINE)
    view.polygon(((19, 20), (23, 17), (29, 18), (33, 21), (28, 20), (22, 22)), 8, "#888b84")
    for x, y, size in ((8, 19, 3), (36, 24, 3), (12, 26, 2), (39, 20, 2)):
        view.oval((x, y, x+size, y+size), 6, STONE, SHADOW)


def family_crypt(view):
    view.block((1, 1, 47, 47), 0, 4, STONE, OUTLINE)
    view.block((3, 3, 45, 45), 4, 6, "#8b8d85", SHADOW)
    view.block((11, 30, 37, 44), 6, 8, STONE, SHADOW)
    view.block((13, 29, 35, 40), 8, 10, EDGE, SHADOW)
    view.block((15, 27, 33, 36), 10, 12, STONE, SHADOW)
    walls = (8, 5, 40, 30)
    view.block(walls, 6, 31, STONE, "#626867")
    left, _, right, front = view.bounds(walls, 31)
    if view.side:
        for x in (left+5, right-9):
            view.draw.rectangle((x, front+7, x+4, front+16), fill=SHADOW, outline=OUTLINE)
            view.draw.line((x+2, front+8, x+2, front+15), fill=STONE)
    else:
        mid = (left+right)//2
        view.draw.polygon(((mid-8, front+22), (mid-8, front+9), (mid-5, front+5),
                           (mid, front+3), (mid+6, front+5), (mid+8, front+9),
                           (mid+8, front+22)), fill=EDGE, outline=OUTLINE)
        view.draw.polygon(((mid-6, front+22), (mid-6, front+10), (mid-3, front+7),
                           (mid+3, front+7), (mid+6, front+10), (mid+6, front+22)),
                          fill="#42434a", outline=OUTLINE)
        view.draw.line((mid, front+8, mid, front+21), fill=OUTLINE)
        view.draw.point(((mid-2, front+15), (mid+2, front+15)), fill="#b09b75")
    for x in (35, 9):
        view.block((x, 25, x+4, 31), 6, 30, "#90958a", "#565d59")
    view.block((6, 3, 42, 32), 30, 33, "#9ca29a", SHADOW)
    view.block((9, 5, 39, 30), 33, 37, "#5f6b6d", "#465253")
    view.block((14, 7, 34, 28), 37, 41, "#6b7978", "#4c5a5b")
    view.block((19, 9, 29, 26), 41, 45, "#82918d", "#5a6667")
    view.surface((21, 10, 27, 25), 45, "#a3a99c")
    view.surface((5, 37, 8, 41), 6, MOSS)
    view.surface((40, 40, 44, 43), 6, MOSS)


def fenced_grave(view):
    grave_bed(view)
    view.block((9, 6, 39, 17), 6, 10, STONE, SHADOW)
    stele(view, 13, 35, 7, 10, "arch")
    view.block((13, 24, 35, 38), 6, 9, "#777f7b", SHADOW)
    view.surface((17, 27, 31, 35), 9, "#8e958a", SHADOW)
    iron = "#59636a"
    for x in (43, 3):
        view.block((x, 17, x+2, 44), 9, 11, iron, OUTLINE)
        view.block((x, 17, x+2, 44), 14, 16, iron, OUTLINE)
        for y in (17, 22, 27, 32, 37, 42):
            view.block((x, y, x+2, y+2), 5, 18, "#7e8989", iron)
    view.block((3, 42, 45, 44), 9, 11, iron, OUTLINE)
    view.block((3, 42, 45, 44), 14, 16, iron, OUTLINE)
    for x in (42, 36, 30, 24, 18, 12, 6):
        view.block((x, 42, x+1, 44), 5, 19, "#7e8989", iron)


def obelisk_grave(view):
    grave_bed(view)
    view.block((7, 5, 41, 24), 6, 9, STONE, SHADOW)
    view.block((10, 7, 38, 21), 9, 13, EDGE, SHADOW)
    view.block((16, 8, 32, 20), 13, 16, STONE, SHADOW)
    obelisk_shaft(view, 24, 14, 16)
    view.block((11, 28, 37, 42), 6, 10, "#89908a", SHADOW)
    view.surface((14, 30, 34, 40), 10, "#606c6b", OUTLINE)
    for row, width in ((32, 10), (34, 7), (36, 8)):
        view.surface((19, row, 19+width, row+1), 10, EDGE)
    for x in (7, 39):
        view.oval((x, 29, x+3, 35), 6, MOSS)
        view.oval((x, 31, x+3, 34), 6, PETAL)


def triple_grave(view):
    grave_bed(view)
    for x, shape, color in ((32, "square", "#838c84"), (18, "arch", "#929590"),
                            (4, "cross", "#727d7b")):
        view.block((x, 17, x+12, 43), 6, 9, color, SHADOW)
        view.surface((x+2, 20, x+10, 40), 9, color, SHADOW)
        view.surface((x+3, 35, x+9, 36), 9, EDGE)
        view.block((x, 4, x+12, 16), 6, 9, color, SHADOW)
        stele(view, x+1, x+11, 6, 9, shape, color)


def plate_inscription(view, plan, height, ink):
    left, _, right, front = view.bounds(plan, height)
    if view.side:
        view.draw.line((left+1, front+3, left+1, front+6), fill=ink)
        return
    view.draw.line((left+3, front+3, right-3, front+3), fill=ink)
    view.draw.line((left+5, front+5, right-5, front+5), fill=ink)
    view.draw.point(((left+2, front+6), (right-2, front+6)), fill=ink)


def limestone_plaque(view):
    view.block((2, 2, 30, 14), 0, 3, "#989b8d", SHADOW)
    panel = (4, 4, 28, 12)
    view.block(panel, 3, 12, "#a9ada2", "#787e76")
    view.block((6, 5, 26, 11), 12, 14, "#c1c2ac", "#94998c")
    plate_inscription(view, panel, 12, SHADOW)


def iron_plaque(view):
    for x in (24, 5):
        view.block((x-2, 4, x+4, 13), 0, 2, "#5f6663", OUTLINE)
        view.block((x, 6, x+2, 9), 2, 13, "#848982", "#353f42")
    panel = (2, 5, 30, 10)
    view.block(panel, 7, 16, "#858b82", "#485356")
    view.block((3, 5, 29, 10), 16, 18, "#9b9983", "#5a605b")
    plate_inscription(view, panel, 16, "#b2a488")


def bronze_plaque(view):
    view.block((2, 1, 30, 15), 0, 3, "#7b7f76", OUTLINE)
    for start, end, height, brass in ((2, 6, 10, "#9f8d67"), (6, 10, 8, "#a58b60"),
                                      (10, 14, 6, "#9b815b")):
        view.block((4, start, 28, end), 3, height, brass, "#665a4d")
        view.surface((7, start+1, 25, end-1), height, "#6d6654", "#85785c")
        view.surface((11, start+2, 21, start+3), height, "#b9a680")
    view.surface((5, 12, 6, 13), 6, "#c0ad85")
    view.surface((26, 12, 27, 13), 6, "#c0ad85")


def slate_plaque(view):
    view.block((2, 3, 30, 13), 0, 3, "#676a72", "#3d434a")
    view.block((5, 4, 27, 12), 3, 5, "#797b83", "#464851")
    stele(view, 4, 28, 5, 5, "broken", "#73737e", "#aaa6a9")


def lantern(view):
    iron, trim = "#373d3e", "#75796d"
    view.block((3, 4, 13, 12), 0, 3, STONE, OUTLINE)
    view.block((5, 5, 11, 11), 3, 5, STONE, SHADOW)
    view.block((7, 7, 9, 9), 5, 23, trim, iron)
    view.block((4, 5, 12, 11), 20, 23, trim, iron)
    glass = (4, 5, 12, 11)
    view.block(glass, 23, 30, "#ad835b", "#9d684b" if view.side else "#b67d50")
    left, _, right, front = view.bounds(glass, 30)
    center = (left + right) // 2
    view.draw.rectangle((center, front+2, center+1, front+5), fill="#eac589")
    view.draw.line((left+1, front+1, left+1, front+6), fill=iron)
    if not view.side:
        view.draw.point((right-1, front+4), fill="#d9a871")
    view.block((3, 4, 13, 12), 30, 32, trim, iron)
    view.block((5, 5, 11, 11), 32, 34, trim, iron)
    view.block((7, 7, 9, 9), 34, 36, STONE, iron)


def stone_bench(view):
    for x in (4, 24):
        view.block((x, 4, x+4, 13), 0, 8, STONE, SHADOW)
    view.block((1, 2, 31, 14), 8, 12, STONE, SHADOW)
    view.surface((2, 3, 30, 13), 12, STONE, EDGE)
    view.surface((4, 4, 9, 6), 12, MOSS)
    view.surface((20, 10, 28, 12), 12, MOSS)
    view.surface((23, 10, 26, 11), 12, LEAF)


def iron_fence(view):
    rail = "#465359"
    width = view.width
    for x in (1, width-5):
        view.block((x-1, 5, x+5, 12), 0, 4, STONE, SHADOW)
    view.block((2, 7, width-2, 9), 7, 9, rail, OUTLINE)
    view.block((2, 7, width-2, 9), 14, 16, rail, OUTLINE)
    for x in range(7, width-4, 5):
        view.block((x, 7, x+1, 9), 4, 18, rail, "#384549")
        view.block((x-1, 7, x+2, 9), 17, 19, STONE, rail)
    for x in (width-4, 1):
        view.block((x, 6, x+3, 10), 1, 20, STONE, OUTLINE)
        view.block((x, 6, x+3, 10), 20, 22, EDGE, rail)


def flower_urn(view):
    view.block((4, 5, 12, 13), 0, 4, STONE, SHADOW)
    view.block((5, 6, 11, 12), 4, 8, STONE, SHADOW)
    view.block((3, 4, 13, 12), 7, 10, STONE, SHADOW)
    view.oval((3, 3, 13, 12), 11, EDGE, OUTLINE)
    view.oval((4, 4, 12, 11), 11, SHADOW)
    view.block((6, 5, 7, 9), 11, 14, LEAF, MOSS)
    view.block((9, 6, 10, 8), 11, 13, LEAF, MOSS)
    view.oval((5, 4, 8, 7), 15, PETAL)
    view.oval((8, 5, 11, 8), 14, "#b2a288")
    view.oval((6, 8, 9, 11), 13, "#947786")


def grave_earth(view):
    base = ((5, 2), (10, 1), (13, 5), (14, 13), (13, 26), (10, 30),
            (4, 29), (2, 25), (1, 14), (3, 7))
    shoulder = ((5, 3), (10, 3), (12, 7), (13, 15), (12, 25), (9, 28),
                (5, 27), (3, 23), (3, 13))
    crown = ((6, 5), (10, 6), (11, 12), (11, 23), (9, 25), (6, 25), (5, 20), (5, 11))
    view.polygon(base, 0, "#413638", "#343032")
    view.polygon(base, 2, "#5b4741", "#3a3232")
    view.polygon(shoulder, 3, "#6f5549")
    view.polygon(crown, 5, "#826652")
    for patch in (((5, 11), (7, 8), (9, 9), (7, 11)), ((8, 13), (11, 12), (11, 16), (9, 16)),
                  ((5, 19), (7, 16), (8, 18), (7, 21)), ((8, 24), (10, 21), (11, 21), (10, 24))):
        view.polygon(patch, 5, "#695045")
    for x, y, height in ((4, 12, 3), (9, 10, 5), (10, 13, 5), (8, 17, 5),
                         (6, 19, 5), (10, 23, 5), (12, 24, 3), (8, 28, 2)):
        view.surface((x, y, x+1, y+1), height, "#9a7d66")


def grave_wreath(draw):
    draw.ellipse((2, 2, 13, 14), fill="#263832")
    draw.ellipse((3, 3, 12, 13), outline="#526956", width=2)
    draw.ellipse((5, 5, 10, 11), fill=(0, 0, 0, 0))
    for x, y in ((4, 5), (7, 3), (10, 4), (12, 7), (10, 11), (5, 11)):
        draw.point((x, y), fill=PETAL)
    draw.polygon(((6, 11), (7, 12), (10, 11), (8, 14), (5, 15)), fill="#a79377")


def petals(draw):
    for x, y, color in ((3, 4, PETAL), (7, 6, "#ba9d89"), (11, 5, "#826778"),
                        (6, 9, "#a18a80"), (10, 11, PETAL), (12, 9, "#b2a288")):
        draw.line((x, y, x + 1, y + 1), fill=color)
    draw.line((3, 10, 8, 13), fill=MOSS)


def broken_pavers(draw):
    draw.polygon(((2, 3), (11, 2), (15, 5), (12, 11), (4, 12), (2, 9)),
                 fill=STONE, outline=OUTLINE)
    draw.line(((3, 4), (10, 3), (13, 5)), fill=EDGE)
    draw.line(((8, 4), (8, 7), (11, 8)), fill=SHADOW)
    draw.polygon(((18, 8), (24, 6), (29, 8), (26, 12), (18, 13)),
                 fill="#566366", outline=OUTLINE)
    draw.line(((19, 9), (23, 7), (27, 8)), fill="#8d9996")
    draw.point([(16, 11), (16, 13), (30, 13)], fill=MOSS)


CEMETERY_OBJECTS = {
    "cemetery_mossy_marker": ("Мшистое надгробие", (1, 1, 18), mossy_marker),
    "cemetery_grave_slab": ("Надгробная плита", (1, 2, 7), grave_slab),
    "cemetery_grave_1x1": ("Малая могила", (1, 1, 20), partial(grave, shape="square")),
    "cemetery_grave_1x2": ("Могила с арочным надгробием", (1, 2, 27), partial(grave, shape="arch")),
    "cemetery_grave_1x3": ("Могила с крестом", (1, 3, 32), partial(grave, shape="cross")),
    "cemetery_grave_2x2": ("Могила с треснувшим надгробием", (2, 2, 26), partial(grave, shape="broken")),
    "cemetery_grave_2x3": ("Двойная могила", (2, 3, 27), partial(grave, shape="double")),
    "cemetery_grave_3x2_arcade": ("Надгробие с тремя арками", (3, 2, 30), arcade_grave),
    "cemetery_grave_3x2_crosses": ("Могила с двумя крестами", (3, 2, 34), cross_pair_grave),
    "cemetery_grave_3x2_sarcophagus": ("Каменный саркофаг", (3, 2, 17), sarcophagus_grave),
    "cemetery_grave_3x2_ruin": ("Разрушенное надгробие", (3, 2, 26), ruined_grave),
    "cemetery_grave_3x3_crypt": ("Семейный склеп", (3, 3, 45), family_crypt),
    "cemetery_grave_3x3_fenced": ("Могила за оградой", (3, 3, 28), fenced_grave),
    "cemetery_grave_3x3_obelisk": ("Могила с обелиском", (3, 3, 45), obelisk_grave),
    "cemetery_grave_3x3_triple": ("Тройное захоронение", (3, 3, 33), triple_grave),
    "cemetery_plaque_2x1_limestone": ("Светлая каменная табличка", (2, 1, 14), limestone_plaque),
    "cemetery_plaque_2x1_iron": ("Чугунная табличка", (2, 1, 18), iron_plaque),
    "cemetery_plaque_2x1_bronze": ("Наклонная бронзовая табличка", (2, 1, 10), bronze_plaque),
    "cemetery_plaque_2x1_slate": ("Треснувшая сланцевая табличка", (2, 1, 22), slate_plaque),
    "cemetery_grave_earth": ("Могильная земля", (1, 2, 5), grave_earth),
    "cemetery_monument": ("Каменный обелиск", (2, 2, 41), monument),
    "cemetery_lantern": ("Кладбищенский фонарь", (1, 1, 36), lantern),
    "cemetery_iron_fence": ("Чугунная ограда", (2, 1, 22), iron_fence),
    "cemetery_iron_fence_short": ("Короткая чугунная ограда", (1, 1, 22), iron_fence),
    "cemetery_stone_bench": ("Каменная скамья", (2, 1, 12), stone_bench),
    "cemetery_flower_urn": ("Каменная ваза с цветами", (1, 1, 15), flower_urn),
}

CEMETERY_FLOOR_OBJECTS = {
    "cemetery_wreath": ("Венок", 1, 1, grave_wreath),
    "cemetery_petals": ("Опавшие лепестки", 1, 1, petals),
    "cemetery_broken_pavers": ("Обломки плит", 2, 1, broken_pavers),
}

GROUND_STYLES = {
    "Мшистая трава": ("#2c423d", "#233632", "#415c4c", "#5a7059"),
    "Сырая земля": ("#463b3b", "#393236", "#594b48", "#746057"),
    "Гравий": ("#414a49", "#353d3e", "#53625f", "#71817b"),
    "Каменная дорожка": ("#495658", "#344044", "#536067", "#74827f"),
}


def cemetery_tiles(tile):
    for index, (name, (base, shade, detail, highlight)) in enumerate(GROUND_STYLES.items()):
        for variant in range(3):
            image = Image.new("RGBA", (tile, tile), base)
            draw = ImageDraw.Draw(image)
            noise = Random(index*17 + variant)
            for _ in range(18):
                x, y = noise.randrange(1, tile-1), noise.randrange(1, tile-1)
                draw.point((x, y), fill=noise.choice((shade, detail, detail, highlight)))
            if name == "Каменная дорожка":
                draw.line((1, 0, tile-2, 0), fill=highlight)
                draw.line((0, tile-1, tile-1, tile-1), fill=shade)
                cut = (4, 10, 7)[variant]
                draw.line((cut, 1, cut, tile-2), fill=shade)
                draw.point((cut+1, 5), fill=detail)
            yield f"{name} · {variant + 1}", image
