"""Mountable and floor props for Mari's greenhouse."""

from pathlib import Path

from PIL import Image, ImageDraw

from mari_wing_art import Furniture, FurnitureView, TILE, image


INK = "#263030"
IRON = "#465753"
SLATE = "#597371"
GLASS = "#3e595a"
FOG = "#7b9590"
CREAM = "#bbb99d"
SOIL = "#4d3c36"
LOAM = "#6c5544"
WOOD = "#544139"
BARK = "#745840"
COPPER = "#9c6f54"
CLAY = "#96594a"
CLAY_LIGHT = "#c68466"
LEAF_DARK = "#384e3f"
LEAF = "#53705a"
LEAF_LIGHT = "#83a176"
ROSE = "#a45d6c"
ROSE_LIGHT = "#d38d8f"
SOURCE = Path(__file__).with_name("sources") / "greenhouse"
BED_SIZES = ((2, 3), (2, 2), (3, 3), (2, 4))


def pot(view, x, y, radius, base, soil=True):
    box = (x - radius, y - radius, x + radius + 1, y + radius + 1)
    view.oval((x-radius+1, y-radius+1, x+radius, y+radius), base, CLAY, INK)
    view.block((x-radius+1, y-radius+1, x+radius, y+radius), base, base+5, CLAY, CLAY)
    view.oval(box, base+5, CLAY_LIGHT, INK)
    if soil:
        view.oval((x-radius+1, y-radius+1, x+radius, y+radius), base+5, SOIL)


def potting_bench(view):
    for x, y in ((2, 2), (43, 2), (2, 11), (43, 11)):
        view.block((x, y, x + 3, y + 3), 0, 17, BARK, WOOD)
    view.block((3, 3, 45, 13), 4, 6, BARK, WOOD)
    view.block((1, 1, 47, 15), 14, 17, BARK, WOOD)
    view.surface((2, 2, 46, 3), 17, COPPER)
    view.surface((4, 5, 16, 13), 17, LOAM, SOIL)
    for x,y in ((7, 7), (10, 10), (13, 8), (19, 10)):
        view.surface((x, y, x+1, y+1), 17, CLAY_LIGHT)
    pot(view, 26, 7, 4, 17)
    pot(view, 36, 7, 3, 17, soil=False)
    view.surface((38, 9, 45, 11), 17, IRON)
    view.surface((41, 9, 45, 10), 17, CREAM)


def rain_cask(view):
    view.oval((2, 2, 14, 14), 0, WOOD, INK)
    view.block((1, 2, 15, 14), 1, 17, BARK, WOOD)
    left, _, right, front = view.bounds((1, 2, 15, 14), 17)
    for x in range(left + 3, right, 3):
        view.draw.line((x, front+2, x, front+14), fill=BARK)
    for y in (front+4,front+12):
        view.draw.line((left, y, right, y), fill=IRON, width=2)
        view.draw.line((left+1, y, right-1, y), fill=SLATE)
    view.oval((1, 1, 15, 15), 17, COPPER, INK)
    view.oval((3, 3, 13, 13), 17, GLASS, IRON)
    view.surface((5, 5, 10, 6), 17, FOG)
    view.surface((9, 7, 11, 8), 17, SLATE)
    view.block((10, 13, 13, 16), 5, 8, COPPER, BARK)


def seed_crates(view):
    view.block((2, 2, 30, 14), 0, 9, BARK, WOOD)
    view.surface((3, 3, 29, 13), 9, SOIL, INK)
    for x in (4,13,22):
        for y in (4,8):
            view.surface((x,y,x+6,y+3), 9, BARK)
            view.surface((x+1,y,x+4,y+1), 9, CLAY_LIGHT)
    left, _, right, front = view.bounds((2, 2, 30, 14), 9)
    view.draw.line((left+1, front+3, right-1, front+3), fill=BARK)
    view.draw.rectangle((left+3, front+4, min(right-2,left+9), front+6), fill=CREAM)


def fern_cloche(view):
    view.oval((2, 2, 14, 14), 2, BARK, INK)
    view.oval((3, 3, 13, 13), 3, SOIL, CLAY)
    x, y, right, bottom = view.bounds((2, 2, 14, 14), 9)
    view.draw.ellipse((x,y-8,right,bottom+5), fill=GLASS, outline=INK)
    view.draw.arc((x+1,y-7,right-1,bottom+3), 176, 322, fill=FOG)
    view.draw.line((x+5,bottom+2,x+7,y-3),fill=LEAF_LIGHT)
    view.draw.line((x+7,y,x+10,y-2),fill=LEAF)
    view.draw.line((x+6,y+1,x+3,y-1),fill=LEAF_LIGHT)
    view.draw.line((x+6,y+4,x+9,y+1),fill=LEAF)
    view.draw.point((x+2,y-2),fill=CREAM)
    view.draw.point((right-2,y+2),fill=FOG)
    view.oval((7,7,9,9), 20, COPPER)


def grafted_rose(view):
    pot(view, 8, 8, 6, 0)
    x, y, _, _ = view.bounds((8, 8, 9, 9), 5)
    sway = -1 if view.side else 1
    view.draw.line((x,y,x+sway,y-17,x+sway,y-25),fill=BARK,width=2)
    view.draw.line((x-2,y,x-2,y-20),fill=COPPER)
    view.draw.line((x-3,y-10,x+1,y-10),fill=CREAM)
    for dx,dy in ((-4,17),(3,20),(-3,24),(4,27),(0,30)):
        px,py=x+dx*sway,y-dy
        view.draw.line((x,y-dy+6,px,py),fill=LEAF)
        view.draw.ellipse((px-2,py-2,px+2,py+1),fill=LEAF_DARK)
        view.draw.point((px,py-1),fill=LEAF_LIGHT)
    for dx,dy in ((-3,24),(4,26),(0,30)):
        px,py=x+dx*sway,y-dy
        view.draw.ellipse((px-2,py-2,px+2,py+2),fill=ROSE,outline=INK)
        view.draw.point((px-1,py-1),fill=ROSE_LIGHT)


def garden_cart(view):
    view.oval((2, 1, 8, 7), 2, IRON, INK)
    view.oval((2, 9, 8, 15), 2, IRON, INK)
    view.block((3, 3, 26, 13), 3, 10, SLATE, IRON)
    view.surface((5, 4, 24, 12), 10, LOAM, INK)
    for x, y in ((7, 6), (11, 8), (16, 5), (19, 8), (22, 6)):
        view.oval((x,y,x+3,y+3),10,BARK)
    view.block((25, 3, 31, 5), 8, 11, BARK, WOOD)
    view.block((25, 11, 31, 13), 8, 11, BARK, WOOD)
    view.block((22, 5, 25, 11), 1, 5, IRON, INK)


def roof_vent(opened):
    art, d = image((32, 32))
    d.rectangle((1, 2, 30, 29), fill=IRON, outline=INK)
    d.rectangle((3, 4, 28, 27), fill=GLASS, outline=SLATE)
    d.line((15, 4, 15, 27), fill=SLATE,width=2)
    for x,y in ((5,8),(10,22),(19,8),(24,17)):
        d.line((x,y,x+2,y-3),fill=FOG)
    if opened:
        d.polygon(((3,4),(28,4),(26,16),(5,16)), fill=SLATE, outline=INK)
        d.polygon(((5,5),(26,5),(24,14),(7,14)), fill=GLASS, outline=FOG)
        d.line((15,5,15,14),fill=SLATE)
        d.line((4,24,7,16),fill=COPPER)
        d.line((27,24,24,16),fill=COPPER)
        d.rectangle((8,18,23,25),fill="#243b3d")
    d.line((3,3,28,3),fill=COPPER)
    d.line((13,25,18,25),fill=COPPER)
    d.point((28,27),fill=CREAM)
    return art


def climate_gauge():
    art, d = image((16, 32))
    d.rounded_rectangle((3,2,12,29),radius=2,fill=WOOD,outline=INK)
    d.ellipse((4,4,11,11),fill=COPPER,outline=INK)
    d.ellipse((5,5,10,10),fill=CREAM)
    d.line((7,8,8,6),fill=IRON)
    d.rectangle((6,13,9,25),fill=SLATE,outline=INK)
    d.line((7,15,7,24),fill=CLAY_LIGHT)
    d.point((8,16),fill=CREAM)
    d.point((8,20),fill=CREAM)
    d.ellipse((6,23,9,26),fill=CLAY)
    return art


def irrigation_manifold():
    art, d = image((48, 16))
    d.line((2,4,44,4,44,13),fill=INK,width=4)
    d.line((2,3,43,3,43,12),fill=COPPER,width=2)
    d.line((2,4,43,4,43,13),fill=LOAM)
    for x,c in ((8,COPPER),(20,ROSE),(33,SLATE)):
        d.line((x,4,x,13),fill=INK,width=4)
        d.line((x,5,x,12),fill=COPPER,width=2)
        d.ellipse((x-3,5,x+3,10),fill=c,outline=INK)
        d.point((x,7),fill=CREAM)
    d.rectangle((2,1,4,6),fill=IRON,outline=INK)
    d.point((42,2),fill=FOG)
    return art


def label_board():
    art, d = image((32, 16))
    d.rectangle((1,1,30,14),fill=BARK,outline=INK)
    d.line((2,2,29,2),fill=COPPER)
    for i, x in enumerate((5,12,20,25)):
        y=4+i%2
        d.rectangle((x,y,x+3,y+6),fill=CREAM,outline=LOAM)
        d.line((x+1,y+2,x+2,y+2),fill=IRON)
        d.point((x+1,y+4),fill=IRON)
    d.point((2,7),fill=FOG)
    d.point((29,7),fill=FOG)
    return art


def seed_shelf():
    art, d = image((32, 16))
    for x,y,w,c in ((3,2,5,CREAM),(10,4,5,CLAY_LIGHT),(17,1,5,CREAM),(24,3,4,LEAF_LIGHT)):
        d.rectangle((x,y,x+w,12),fill=c,outline=WOOD)
        d.line((x+1,y+3,x+w-1,y+3),fill=LOAM)
        d.point((x+2,y+5),fill=LEAF)
    d.rectangle((1,10,30,13),fill=BARK,outline=INK)
    d.line((2,10,29,10),fill=COPPER)
    d.point((5,14),fill=IRON)
    d.point((26,14),fill=IRON)
    return art


def wall_trellis(roses):
    art, d = image((32, 32))
    for x in (3,15,28):
        d.line((x,1,x,30), fill=INK,width=3)
        d.line((x,1,x,29),fill=BARK)
    for y in (5,15,25):
        d.line((2,y,29,y),fill=WOOD,width=2)
    d.line((6,31,9,24,7,19,12,13,11,8,17,3),fill=LEAF_DARK,width=3)
    d.line((22,31,22,25,18,19,22,12,25,9,26,4),fill=LEAF,width=2)
    for x,y in ((8,24),(10,17),(8,12),(15,10),(19,22),(23,19),(23,13),(27,7),(15,5)):
        d.ellipse((x-3,y-2,x+2,y+1),fill=LEAF_DARK)
        d.line((x-2,y,x+1,y-1),fill=LEAF_LIGHT)
    if roses:
        for x,y in ((12,11),(22,18),(26,5),(7,23)):
            d.ellipse((x-2,y-2,x+2,y+2),fill=ROSE,outline=WOOD)
            d.point((x,y-1),fill=ROSE_LIGHT)
            d.point((x+1,y),fill=CLAY_LIGHT)
    return art


def moth_box():
    art, d = image((16, 16))
    d.rounded_rectangle((1,1,14,14),radius=2,fill=WOOD,outline=INK)
    d.rectangle((3,3,12,11),fill=GLASS,outline=COPPER)
    d.polygon(((7,6),(4,4),(4,8),(7,9),(8,9),(11,8),(11,4),(8,6)),fill=CREAM,outline=INK)
    d.line((7,6,7,9),fill=BARK)
    d.line((5,12,10,12),fill=FOG)
    return art


def drying_rack():
    art, d = image((32, 32))
    d.rectangle((1,2,30,7),fill=WOOD,outline=INK)
    d.line((2,3,29,3),fill=COPPER)
    for x,last,c in ((6,24,LEAF),(15,28,LOAM),(23,23,LEAF_DARK)):
        d.line((x,6,x,14,x-2,last),fill=CREAM)
        for i in range(3):
            y=15+i*3
            d.line((x,y,x-4+i,y+4),fill=c,width=2)
            d.line((x-1,y+1,x+3-i,y+6),fill=LEAF_LIGHT)
        d.point((x,12),fill=CLAY_LIGHT)
    return art


def creeping_ivy():
    art, d = image((32, 32))
    d.line((2,30,7,23,5,17,12,13,16,6,23,4,30,1),fill=LEAF_DARK,width=3)
    for x,y in ((5,25),(8,21),(5,17),(10,13),(14,11),(16,7),(21,6),(24,4),(27,2)):
        d.polygon(((x-3,y),(x,y-3),(x+3,y-1),(x+2,y+2),(x,y+3)),fill=LEAF,outline=LEAF_DARK)
        d.line((x-1,y+1,x+1,y-1),fill=LEAF_LIGHT)
    return art


def shade_crank():
    art, d = image((16, 32))
    d.rectangle((4,2,11,27),fill=IRON,outline=INK)
    d.line((7,3,7,24),fill=COPPER,width=2)
    d.ellipse((4,15,11,22),fill=WOOD,outline=INK)
    d.ellipse((6,17,9,20),fill=SLATE)
    d.line((7,18,12,22,13,26),fill=CLAY_LIGHT,width=2)
    d.ellipse((11,24,14,28),fill=IRON,outline=INK)
    d.point((7,5),fill=CREAM)
    return art


def gardener_bell():
    art, d = image((16, 16))
    d.line((2,2,12,2,12,6),fill=IRON,width=2)
    d.line((8,4,8,7),fill=COPPER)
    d.polygon(((6,6),(10,6),(11,10),(13,12),(3,12),(5,10)),fill=COPPER,outline=INK)
    d.line((6,7,5,10),fill=CLAY_LIGHT)
    d.point((8,13),fill=CREAM)
    return art


def planting_bed(view, roses, wilted=False):
    width, depth = view.width, view.depth
    bed = (1, 1, width - 1, depth - 1)
    view.block(bed, 0, 7, BARK, WOOD)
    view.surface((3, 3, width - 3, depth - 3), 7, SOIL, INK)
    view.surface((2, 2, width - 2, 3), 7, COPPER)
    view.surface((2, 3, 3, depth - 3), 7, COPPER)
    left, _, right, front = view.bounds(bed, 7)
    view.draw.line((left + 1, front + 2, right - 1, front + 2), fill=BARK)
    for x in range(left + 3, right, TILE):
        view.draw.point((x, front + 2), fill=CREAM)
        view.draw.point((x, front + 5), fill=INK)
    for row, y in enumerate(range(8, depth - 5, 10)):
        view.surface((6, y + 3, width - 6, y + 4), 7, LOAM)
        for column, x in enumerate(range(8, width - 5, 10)):
            px = x + row % 2
            py = y + column % 2
            if wilted:
                if (row + column) % 3 != 1:
                    view.polygon(((px-3, py+2), (px, py-2), (px+4, py), (px+1, py+4)),
                                 8, "#7b6244", BARK)
                    view.surface((px, py, px+3, py+1), 8, "#a18456")
                elif not roses:
                    view.oval((px-3, py-2, px+3, py+3), 9, LEAF, LEAF_DARK)
                continue
            view.oval((px - 4, py - 2, px + 4, py + 4), 8, LEAF_DARK)
            view.oval((px - 3, py - 3, px + 1, py + 1), 9, LEAF)
            view.oval((px, py - 1, px + 4, py + 2), 9, LEAF)
            view.surface((px, py - 3, px + 2, py - 1), 10, LEAF_LIGHT)
            if roses and (row + column) % 3 != 1:
                view.oval((px - 1, py - 2, px + 3, py + 2), 11, ROSE, INK)
                view.surface((px, py - 1, px + 2, py), 11, ROSE_LIGHT)


def glaze_bed(art, view):
    left, back, right, front = 2, 2, view.width - 3, view.depth - 3
    middle = view.width // 2

    def point(x, y, height):
        return view.bounds((x, y, x + 1, y + 1), height)[:2]

    def cross_section(y):
        return (point(left, y, 14), point(middle, y, 22), point(right, y, 14))

    far_left, far_ridge, far_right = cross_section(back)
    near_left, near_ridge, near_right = cross_section(front)
    foot_left, foot_right = point(left, front, 7), point(right, front, 7)
    side_foot = point(left, back, 7)
    overlay, glass = image(art.size)
    glass.polygon((far_left, near_left, foot_left, side_foot), fill=(80, 120, 110, 125))
    glass.polygon((near_left, near_ridge, near_right, foot_right, foot_left), fill=(90, 133, 119, 130))
    glass.polygon((far_left, far_ridge, near_ridge, near_left), fill=(102, 143, 126, 128))
    glass.polygon((far_ridge, far_right, near_right, near_ridge), fill=(76, 118, 110, 125))
    art.alpha_composite(overlay)
    draw = ImageDraw.Draw(art)
    for rib in (cross_section(y) for y in range(back, front, TILE)):
        draw.line(rib, fill=IRON)
    draw.line((far_left, far_ridge, far_right, near_right, near_ridge, near_left, far_left), fill=IRON)
    draw.line((far_ridge, near_ridge), fill=FOG)
    draw.line((side_foot, far_left, near_left, foot_left, foot_right, near_right), fill=COPPER)
    for y in range(back + 5, front - 2, TILE):
        draw.line((point(left + 3, y, 17), point(left + 6, y + 2, 18)), fill=CREAM)
        draw.point(point(right - 3, y + 4, 17), fill=FOG)
    draw.line((point(middle - 2, front, 10), point(middle + 2, front, 10)), fill=CREAM)


def bed_sprites():
    assets = {}
    for width, depth in BED_SIZES:
        for key, title, covered in (
            ("bed", "Открытая грядка", False),
            ("cold_frame", "Мини-парник", True),
        ):
            name = f"{title} {width} × {depth}"
            spec = Furniture(name, width, depth, 24 if covered else 12)
            views = {}
            for facing, side in (("front", False), ("side", True)):
                columns, rows = spec.floor(side)
                art, paint = image((columns*TILE, rows*TILE + spec.rise))
                view = FurnitureView(paint, spec, side)
                planting_bed(view, roses=not covered)
                if covered:
                    glaze_bed(art, view)
                views[facing] = (art, (columns, rows))
            assets[f"greenhouse_{key}_{width}x{depth}"] = (name, views)
    return assets


def runoff_grate(d):
    d.rectangle((1,3,14,12),fill=IRON,outline=INK)
    d.rectangle((3,5,12,10),fill=INK)
    for x in (4,7,10):
        d.line((x,5,x,10),fill=FOG)
    d.point((2,7),fill=CREAM)
    d.point((13,7),fill=CREAM)


def damp_moss(d):
    d.polygon(((1,11),(4,7),(8,9),(12,4),(15,6),(20,6),(23,2),(28,5),(31,4),
               (31,13),(27,15),(21,13),(15,15),(10,12),(4,15)),fill=LEAF_DARK)
    for x,y,length in ((3,11,3),(8,10,3),(11,8,6),(17,10,4),(22,7,6),(27,11,4)):
        d.line((x,y,x+length,y-1),fill=LEAF)
        d.point((x+1,y-1),fill=LEAF_LIGHT)


def wet_patch(d):
    d.polygon(((1,8),(6,6),(11,2),(18,3),(24,5),(30,5),(29,10),(24,11),
               (19,13),(14,12),(9,14),(5,11),(1,11)),fill="#425957",outline="#364b4b")
    d.line((5,9,10,8,12,6,17,6),fill=SLATE)
    d.line((16,8,22,8,25,7),fill=FOG)
    d.line((19,10,23,10),fill=SLATE)


def pot_chips(d):
    for pts in (((2,6),(7,3),(9,6),(5,9)),((9,10),(14,7),(14,11),(11,13)),((3,11),(7,10),(7,14))):
        d.polygon(pts,fill=CLAY,outline=WOOD)
        d.line((pts[0],pts[1]),fill=CLAY_LIGHT)
    d.point(((1,9),(12,4),(9,14)),fill=LOAM)


def wet_labels(d):
    for pts in (((3,4),(11,7),(10,9),(2,6)),((12,10),(20,6),(21,8),(13,12)),((23,5),(29,5),(29,7),(23,7))):
        d.polygon(pts,fill=CREAM,outline=BARK)
    d.point(((5,6),(7,7),(16,9),(18,8),(26,6)),fill=IRON)
    d.point(((5,9),(12,9),(19,10),(27,10)),fill=LOAM)


def rolled_hose(d):
    for b in ((2,3,24,12),(5,5,22,10)):
        d.ellipse(b,outline=INK,width=3)
        d.ellipse(b,outline=LEAF,width=2)
    d.line((22,10,26,10,30,7),fill=INK,width=3)
    d.line((22,10,26,10,30,7),fill=LEAF,width=2)
    d.point((29,7),fill=COPPER)
    d.point((30,7),fill=CREAM)


def muddy_tracks(d):
    for x,y in ((5,5),(13,10),(21,5),(27,10)):
        d.ellipse((x-2,y-3,x+2,y),fill=SOIL)
        d.rectangle((x-1,y+2,x+1,y+3),fill=LOAM)
        d.point((x-1,y-1),fill=BARK)


def seed_husks(d):
    for x,y in ((3,5),(6,3),(8,8),(11,6),(12,10),(4,10),(9,12),(13,7)):
        d.line((x,y,x+1,y-1),fill=BARK,width=2)
        d.point((x,y),fill=CLAY_LIGHT)
    d.point(((3,7),(7,10),(11,12)),fill=SOIL)


def greenery_sprites():
    """Return sprites keyed by catalog category with explicit cell footprints."""
    with Image.open(SOURCE / "wardian-front.png") as front, Image.open(SOURCE / "wardian-side.png") as side:
        furniture = {"greenhouse_wardian_case": ("Стеклянная витрина с папоротником", {
            "front": (front.convert("RGBA"), (2, 1)),
            "side": (side.convert("RGBA"), (1, 2)),
        })}
    for key, name, width, depth, rise, draw in (
        ("greenhouse_potting_bench", "Стол для пересадки", 3, 1, 27, potting_bench),
        ("greenhouse_cask", "Бочка для дождевой воды", 1, 1, 20, rain_cask),
        ("greenhouse_seed_crates", "Подписанные ящики для рассады", 2, 1, 10, seed_crates),
        ("greenhouse_cloche", "Папоротник под колпаком", 1, 1, 22, fern_cloche),
        ("greenhouse_grafted_rose", "Привитая роза с подвязкой", 1, 1, 33, grafted_rose),
        ("greenhouse_cart", "Тачка с землёй", 2, 1, 14, garden_cart),
    ):
        spec = Furniture(name, width, depth, rise)
        views = {}
        for variant, side in (("front", False), ("side", True)):
            columns, rows = spec.floor(side)
            art, paint = image((columns*TILE, rows*TILE + rise))
            draw(FurnitureView(paint, spec, side))
            views[variant] = (art, (columns, rows))
        furniture[key] = (name, views)
    furniture.update(bed_sprites())

    floor = {}
    for key, name, columns, draw in (
        ("greenhouse_grate", "Решётка для стока воды", 1, runoff_grate),
        ("greenhouse_moss", "Мох вдоль доски", 2, damp_moss),
        ("greenhouse_wet_patch", "Влажный след под поливом", 2, wet_patch),
        ("greenhouse_pot_chips", "Черепки терракотового горшка", 1, pot_chips),
        ("greenhouse_wet_labels", "Намокшие этикетки", 2, wet_labels),
        ("greenhouse_hose", "Свёрнутый поливочный шланг", 2, rolled_hose),
        ("greenhouse_muddy_tracks", "Следы садовых ботинок", 2, muddy_tracks),
        ("greenhouse_seed_husks", "Рассыпанные семена и шелуха", 1, seed_husks),
    ):
        front, paint = image((columns*TILE, TILE))
        draw(paint)
        side = front.transpose(Image.Transpose.ROTATE_270)
        floor[key] = (name, {"front": (front, (columns,1)), "side": (side, (1,columns))})
    walls = {}
    for key, name, variants in (
        ("greenhouse_vent", "Фрамуга", {"2x2_closed": roof_vent(False), "2x2_open": roof_vent(True)}),
        ("greenhouse_gauge", "Термометр и гигрометр", {"1x2": climate_gauge()}),
        ("greenhouse_manifold", "Медная разводка с вентилями", {"3x1": irrigation_manifold()}),
        ("greenhouse_tags", "Доска с бирками растений", {"2x1": label_board()}),
        ("greenhouse_seed_shelf", "Полка с пакетами семян", {"2x1": seed_shelf()}),
        ("greenhouse_wall_trellis", "Шпалера с побегами", {"2x2": wall_trellis(False)}),
        ("greenhouse_climbing_rose", "Шпалера с плетистой розой", {"2x2": wall_trellis(True)}),
        ("greenhouse_moth_box", "Витрина с ночной бабочкой", {"1x1": moth_box()}),
        ("greenhouse_herb_rack", "Сушилка для трав", {"2x2": drying_rack()}),
        ("greenhouse_wall_ivy", "Плющ в углу стены", {"2x2": creeping_ivy()}),
        ("greenhouse_shade_crank", "Рукоять затеняющей шторы", {"1x2": shade_crank()}),
        ("greenhouse_bell", "Садовый колокольчик", {"1x1": gardener_bell()}),
    ):
        walls[key]=(name,{variant:(art,(art.width//TILE,art.height//TILE)) for variant,art in variants.items()})
    return {"objects": furniture, "floor_objects": floor, "wall_objects": walls}
