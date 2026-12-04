"""Build the 16-pixel Hoshi room sprite pack and its preview catalog."""

from html import escape
import json
from pathlib import Path
from random import Random
from zipfile import ZIP_DEFLATED, ZipFile

from PIL import Image, ImageDraw, ImageFont

from build_courtyard import floor_tile, wall_face, wall_top
from mari_wing_art import FURNITURE, Furniture, FurnitureView, TILE, draw_furniture, image


ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / "Assets/Mansion"
PACK = ASSETS / "Locations/Hoshi-Room"
PREVIEW = ROOT / "Output/Hoshi-Room-Concepts"
INK = "#272027"
DARK_WOOD = "#473036"
WOOD = "#69483e"
EDGE = "#a8785a"
LITE = "#8c614c"
BRASS = "#ae8655"
PAPER = "#c3ae89"
CREAM = "#e3c9a1"
RED = "#8f5257"
RUBY = "#b56e65"
OLIVE = "#626a53"
STEEL = "#526069"
METAL = "#93a09c"
NIGHT = "#353440"
ARCHIVE, WORKSHOP, CLUTTER, REFUGE, PHOTO_WALL = range(1, 6)
CONCEPTS = {
    ARCHIVE: "Архив снимков",
    WORKSHOP: "Ремонтная мастерская",
    CLUTTER: "Чулан с коробками",
    REFUGE: "Тихое убежище",
    PHOTO_WALL: "Стена снимков особняка",
}


def dump(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n")


def drawer(draw, bounds, label=False):
    x, y, right, bottom = bounds
    draw.rectangle(bounds, fill=DARK_WOOD, outline=INK)
    draw.line((x + 1, y + 1, right - 1, y + 1), fill=LITE)
    middle = (x + right) // 2
    if label:
        draw.rectangle((middle-3, y+2, middle+3, y+4), fill=PAPER)
    else:
        draw.line((middle-2, y+3, middle+2, y+3), fill=BRASS)


def print_on_table(view, x, y, top, value):
    view.surface((x, y, x + 7, y + 6), top, PAPER, INK)
    view.surface((x + 1, y + 1, x + 6, y + 4), top, value)
    view.surface((x + 1, y + 3, x + 4, y + 4), top, STEEL)


def bench(view, kind):
    w, d = view.width, view.depth
    top = 14
    for x in (2, w - 5):
        for y in (2, d - 5):
            view.block((x, y, x + 3, y + 3), 0, top, LITE, DARK_WOOD)
    view.block((4, 4, w - 4, d - 3), 3, 5, WOOD, DARK_WOOD)
    view.block((3, 3, 15, d - 2), 3, top - 1, WOOD, DARK_WOOD)
    view.block((w - 15, 3, w - 3, d - 2), 3, top - 1, WOOD, DARK_WOOD)
    for x0, x1 in ((4, 14), (w - 14, w - 4)):
        if not view.side:
            left, _, right, y = view.bounds((x0, 3, x1, d - 2), top - 1)
            drawer(view.draw, (left, y + 2, right, y + 7), kind == "archive")
    view.block((1, 1, w - 1, d - 1), top - 3, top, LITE, WOOD)
    for row in range(3, d - 2, 4):
        view.surface((3, row, w - 3, row + 1), top, WOOD if row % 3 else EDGE)
    view.surface((2, d - 2, w - 2, d - 1), top, EDGE)
    if kind in {"archive", "print"}:
        for i, x in enumerate(range(8, w - 12, 14)):
            if kind == "archive":
                view.block((x, 3, x+12, 12), top, top+4, WOOD, DARK_WOOD)
                for y in (4, 7):
                    view.surface((x+1, y, x+11, y+2), top+4, PAPER, INK)
            print_on_table(view, x + 2, d - 10, top, (STEEL, RED, NIGHT)[i % 3])
        view.block((w-14, 3, w-5, 9), top, top+4, PAPER, WOOD)
    if kind in {"vice", "camera", "small"}:
        center = w // 2
        view.surface((center - 10, 4, center + 10, d - 6), top, "#777465", "#544e46")
        for y in range(6, d - 7, 3):
            view.surface((center-8, y, center+8, y+1), top, "#898472")
        view.block((5, 4, 15, 12), top, top+3, WOOD, DARK_WOOD)
        for x in range(7, 14, 2):
            view.surface((x, 5, x+1, 10), top+3, METAL)
        if kind == "vice":
            view.block((21, d-11, 33, d-3), top, top+5, STEEL, NIGHT)
            view.block((21, d-10, 24, d-4), top+5, top+8, METAL, STEEL)
            view.block((29, d-10, 33, d-4), top+5, top+8, METAL, STEEL)
            px, py = view.bounds((28, d - 3, 29, d - 2), top + 1)[:2]
            view.draw.line((px-4, py, px+4, py+3), fill=METAL)
        if kind == "camera":
            draw_camera(view, center-6, d//2, top)
            view.oval((center+8, d//2, center+16, d//2+7), top, INK, METAL)
            view.surface((center-15, d-9, center-8, d-7), top, PAPER)
            for x in range(center + 7, center + 14, 3):
                view.surface((x, d-9, x+1, d-8), top, BRASS)
        if kind != "camera":
            lamp(view, w-11, 8, top, OLIVE if kind == "vice" else RED)
    if kind == "tea":
        center = w // 2
        view.surface((center-10, 3, center+9, 12), top, PAPER, INK)
        view.surface((center-9, 4, center-2, 10), top, STEEL, CREAM)
        view.surface((center, 4, center+8, 10), top, RED, CREAM)
        view.surface((center-1, 4, center, 11), top, DARK_WOOD)
        view.surface((w-22, 3, w-3, 13), top, DARK_WOOD, BRASS)
        kettle(view, w-15, 6, top)


def draw_camera(view, x, y, base):
    view.block((x, y, x+12, y+6), base, base+7, STEEL, NIGHT)
    view.surface((x+2, y+1, x+10, y+3), base+7, METAL)
    left, top, right, front = view.bounds((x+3, y+5, x+10, y+6), base+6)
    if view.side:
        view.draw.line((left, top, right - 3, front), fill=BRASS)
    else:
        view.draw.ellipse((left, front-1, right, front+5), fill=INK, outline=METAL)
        view.draw.rectangle((left+2, front+1, right-2, front+3), fill=STEEL)
        view.draw.point((left+2, front+1), fill=CREAM)


def lamp(view, x, y, base, shade):
    view.oval((x-4, y-3, x+5, y+4), base, BRASS, INK)
    left, foot, _, _ = view.bounds((x, y, x+1, y+1), base)
    delta = 3 if view.side else -5
    view.draw.line((left, foot, left+3, foot-10, left+delta, foot-16), fill=INK, width=3)
    view.draw.line((left, foot-1, left+3, foot-10, left+delta, foot-16), fill=BRASS)
    view.draw.polygon(((left+delta-3, foot-16), (left+delta+2, foot-16),
                       (left+delta+3, foot-11), (left+delta-6, foot-11)), fill=shade, outline=INK)
    view.draw.line((left+delta-5, foot-11, left+delta+2, foot-11), fill=CREAM)


def kettle(view, x, y, base):
    view.oval((x-5, y-3, x+5, y+4), base, DARK_WOOD)
    left, bottom, _, _ = view.bounds((x, y, x+1, y+1), base)
    view.draw.arc((left+2, bottom-7, left+7, bottom-2), 270, 93, fill=METAL)
    view.draw.ellipse((left-5, bottom-8, left+4, bottom+2), fill=STEEL, outline=INK)
    view.draw.line((left-3, bottom-6, left+1, bottom-7), fill=METAL)
    view.draw.line((left-4, bottom-3, left-8, bottom-6), fill=METAL)
    view.oval((x+6, y+2, x+11, y+7), base+1, CREAM, PAPER)
    view.oval((x+7, y+3, x+10, y+6), base+1, DARK_WOOD)


def archive_module(view):
    w, d = view.width, view.depth
    view.block((1, 2, w-1, d-2), 0, 13, LITE, WOOD)
    left, _, right, y = view.bounds((1, 2, w-1, d-2), 13)
    for off in (2, 7):
        drawer(view.draw, (left+2, y+off, right-2, y+off+4), True)
    carton(view, 3, 4, 14, 16, 13, 7, False)
    carton(view, 16, 4, 29, 17, 13, 8, False)


def carton(view, x, y, right, bottom, base, h, wooden):
    top, face = (LITE, WOOD) if wooden else ("#9b7955", "#755339")
    view.block((x, y, right, bottom), base, base+h, top, face)
    left, back, edge, front = view.bounds((x, y, right, bottom), base+h)
    center = (left + edge) // 2
    if wooden:
        view.draw.line((left+1, front+1, edge-1, front+1), fill=EDGE)
        view.draw.line((left+2, front+h-2, edge-2, front+2), fill=TOP_CRATE, width=2)
        view.draw.line((left+2, back+1, left+2, front), fill=DARK_WOOD)
    else:
        view.draw.line((center, back+1, center, front+3), fill=PAPER, width=2)
        if h >= 8:
            view.draw.rectangle((max(left+2, edge-6), front+3, edge-2, front+5), fill=BRASS)


TOP_CRATE = "#926c52"


def boxes(view, kind):
    if kind == "tower":
        carton(view, 1, 4, 23, 21, 0, 12, True)
        carton(view, 22, 9, 46, 30, 0, 15, False)
        carton(view, 5, 4, 22, 19, 12, 13, False)
        carton(view, 27, 8, 44, 26, 15, 11, True)
        carton(view, 29, 8, 42, 19, 26, 8, False)
    elif kind == "low":
        carton(view, 1, 2, 17, 15, 0, 12, True)
        carton(view, 14, 4, 31, 15, 0, 8, False)
    else:
        w, d = view.width, view.depth
        view.block((1, 2, w-1, d-2), 0, 6, LITE, WOOD)
        view.surface((2, 3, w-2, d-3), 6, DARK_WOOD)
        for x,y,height in ((3,2,13),(6,5,14),(3,8,11)):
            view.block((x, y, x+7, y+2), 6, height, PAPER, PAPER)
            px, _, right, py = view.bounds((x,y,x+7,y+2),height)
            if not view.side:
                view.draw.rectangle((px+1, py+1, right-1, py+4), fill=STEEL)
                view.draw.point((px+2,py+3),fill=BRASS)
        left, _, right, y = view.bounds((1, 2, w-1, d-2), 6)
        view.draw.line((left+4, y+2, right-4, y+2), fill=EDGE)


def timber_rack(view):
    w, d = view.width, view.depth
    view.block((1, 1, w-1, d-1), 0, 6, WOOD, DARK_WOOD)
    for x, y, h in ((4, 4, 43), (12, 5, 35), (22, 3, 50), (31, 6, 31), (42, 9, 41), (52, 4, 37)):
        view.block((x, y, x+7, y+4), 5, h, EDGE, LITE)
        left, _, right, front = view.bounds((x, y, x+7, y+4), h)
        view.draw.line((left+1, front+3, left+1, front+h-8), fill=WOOD)
        view.draw.line((right-1, front+4, right-1, front+h-10), fill=EDGE)
    view.block((2, d-7, w-2, d-3), 12, 17, LITE, DARK_WOOD)
    view.block((2, 2, 6, d-2), 0, 9, LITE, WOOD)
    view.block((w-6, 1, w-2, d-2), 0, 9, LITE, WOOD)


def roll(view, x, y, h, tone):
    end = (x-3, y-2, x+4, y+3)
    lx, _, right, base = view.bounds(end, 0)
    _, cap_top, _, cap_front = view.bounds(end, h)
    view.draw.rounded_rectangle((lx, cap_top, right, base), 2, fill=tone, outline=INK)
    view.oval(end, h, PAPER, DARK_WOOD)
    view.oval((x-1, y-1, x+2, y+2), h, WOOD)
    view.draw.line((lx+2, cap_front+2, lx+2, base-2), fill=PAPER)
    middle = (cap_front + base) // 2
    view.draw.line((lx+1, middle, right-1, middle+1), fill=DARK_WOOD)


def bolts(view):
    roll(view, 8, 6, 27, "#8c7064")
    roll(view, 17, 9, 22, "#917853")
    roll(view, 24, 6, 30, "#76667a")


def bedside(view):
    view.block((1, 1, 15, 15), 0, 11, LITE, WOOD)
    left, _, right, front = view.bounds((1, 1, 15, 15), 11)
    drawer(view.draw, (left+2, front+2, right-2, front+8))
    lamp(view, 8, 7, 11, RUBY)
    view.surface((2, 9, 8, 13), 11, RED, INK)


def tripod(view):
    center = view.bounds((8, 8, 9, 9), 27)[:2]
    for x, y in ((2, 11), (13, 12), (9, 3)):
        foot = view.bounds((x, y, x+1, y+1), 0)[:2]
        view.draw.line((*center, *foot), fill=INK, width=3)
        view.draw.line((*center, *foot), fill=EDGE)
        view.draw.line((foot[0], foot[1], foot[0]+1, foot[1]), fill=METAL)
    draw_camera(view, 2, 4, 26)


def rolled_plan(view):
    view.block((2, 3, 30, 13), 0, 7, LITE, WOOD)
    view.block((4, 6, 26, 10), 7, 12, PAPER, EDGE)
    for x in (7, 22):
        view.surface((x, 6, x+2, 10), 12, DARK_WOOD)
    view.surface((7, 9, 22, 12), 7, PAPER, BRASS)
    view.surface((9, 10, 17, 11), 7, STEEL)


def quilted_screen(view):
    for x, y in ((2, 10), (15, 3), (31, 11), (45, 3)):
        view.block((x, y, x+2, y+3), 0, 25, EDGE, DARK_WOOD)
    folds = ((3,11),(16,4),(32,12),(45,4))
    for left, right in zip(folds, folds[1:]):
        x0, y0 = view.bounds((*left, left[0]+1, left[1]+1), 23)[:2]
        x1, y1 = view.bounds((*right, right[0]+1, right[1]+1), 23)[:2]
        view.draw.polygon(((x0,y0), (x1,y1), (x1,y1+19), (x0,y0+19)), fill="#8a6c68", outline=INK)
        view.draw.line((x0,y0+1,x1,y1+1), fill=PAPER)
        view.draw.line((x0,y0+17,x1,y1+17), fill=RED)
        view.draw.line(((x0+x1)//2, (y0+y1)//2+3, (x0+x1)//2+1, (y0+y1)//2+11), fill=LITE)


def rug():
    art, d = image((32,32))
    bounds = (3,1,29,30)
    d.ellipse(bounds, fill=INK)
    d.ellipse((4,2,28,29), fill=RED, outline=EDGE)
    d.ellipse((7,5,25,26), outline=PAPER)
    d.ellipse((9,7,23,24), fill=DARK_WOOD, outline=RUBY)
    d.polygon(((16,8), (21,16), (16,23), (11,16)), fill="#a37b68", outline=BRASS)
    d.line((15,18,16,15,20,16), fill=INK)
    for xy in ((12,3),(20,5),(21,19),(25,16),(7,13),(6,20),(11,24),(16,28)):
        d.point(xy, fill=LITE)
    return art


def photo(draw, x, y, w, h, scene):
    draw.rectangle((x, y, x+w-1, y+h-1), fill=PAPER, outline=INK)
    draw.rectangle((x+1, y+1, x+w-2, y+h-3), fill=scene)
    mx, my = x+w//2, y+h//2
    draw.rectangle((mx-2,my-1,mx+2,my+1), fill=NIGHT)
    draw.polygon(((mx-3,my-1),(mx,my-4),(mx+3,my-1)), fill=INK)
    draw.point((mx, my), fill=BRASS)
    draw.point((mx, y), fill=CREAM)


def photographs(kind):
    if kind == "thread":
        art, d = image((112,32))
        pins = [(4,9), (20,4), (37,11), (54,4), (72,10), (88,3), (98,15)]
        for i, (x,y) in enumerate(pins):
            photo(d,x,y,12,13,(STEEL,"#6e594b","#6b555d")[i % 3])
        d.line([(x+5,y+2) for x,y in pins], fill=RED)
        for x,y in pins:
            d.point((x+5,y+2), fill=BRASS)
        d.rectangle((59,12,63,17), fill="#49404b")
        d.point((62,15), fill=CREAM)
    elif kind == "pair":
        art, d = image((32,16))
        photo(d,2,2,13,13,STEEL)
        photo(d,17,1,12,13,"#705b56")
    else:
        art, d = image((64,32))
        d.rounded_rectangle((1,1,62,29), 1, fill=WOOD, outline=INK)
        d.rectangle((4,4,59,26), fill="#8a674e", outline=EDGE)
        for i, (x,y,w,h) in enumerate(((8,9,10,14),(21,6,9,12),(34,11,11,14),(49,7,9,13),(22,18,8,7))):
            photo(d,x,y,w,h,(STEEL,"#6e594b","#6b555d")[i % 3])
    return art


def wall_tools():
    art, d = image((80,32))
    d.rectangle((1,5,78,27), fill=WOOD, outline=INK)
    d.rectangle((4,8,75,24), fill=DARK_WOOD, outline=LITE)
    for x in range(8, 76, 8):
        d.point((x,10), fill=BRASS)
        d.point((x,23), fill=WOOD)
    for x,h in ((9,10),(33,11),(39,10),(45,8)):
        d.line((x,10,x,10+h), fill=METAL)
        d.line((x,12+h,x,14+h), fill=BRASS, width=2)
    d.arc((18,10,25,17), 5, 320, fill=METAL)
    d.line((21,16,19,23), fill=RUBY)
    d.line((22,16,25,23), fill=RUBY)
    d.line((55,11,55,22,63,22), fill=METAL, width=2)
    d.polygon(((66,13),(74,12),(72,20),(66,20)), fill=STEEL, outline=METAL)
    d.rectangle((66,12,68,17), fill=BRASS, outline=INK)
    return art


def picture_light():
    art, d = image((32,16))
    d.rectangle((12,2,20,8), fill=DARK_WOOD, outline=INK)
    d.line((12,3,20,3), fill=BRASS)
    d.line((15,3,15,6,7,9), fill=METAL)
    d.line((17,3,17,6,25,9), fill=STEEL)
    d.rounded_rectangle((2,8,29,13), radius=2, fill=BRASS, outline=INK)
    d.line((4,11,27,11), fill=CREAM)
    d.line((4,12,27,12), fill=RUBY)
    return art


def lantern():
    art, d = image((16,32))
    d.rectangle((6,3,10,24), fill=DARK_WOOD, outline=INK)
    d.arc((3,3,12,13), 190, 350, fill=BRASS)
    d.rectangle((5,10,11,22), fill=INK)
    d.ellipse((5,11,11,22), fill="#bc784b", outline=BRASS)
    d.ellipse((6,13,10,20), fill=CREAM)
    d.point((8,17), fill="#f3d9aa")
    d.line((5,10,11,10), fill=EDGE)
    d.line((5,22,11,22), fill=BRASS)
    return art


def corner_web():
    art, d = image((32,32))
    pairs = ((30,29),(30,17),(25,15),(12,14),(6,5))
    for x,y in pairs:
        d.line((30,3,x,y), fill="#776971")
    for step in (0.25,0.5,0.73,0.96):
        d.line([(int(30+(x-30)*step), int(3+(y-3)*step)) for x,y in pairs], fill="#8e7b80")
    d.point((26,8), fill=PAPER)
    return art


def side_wall(front):
    """Project the decorated face along a receding wall and draw its exposed side."""
    w, h = front.size
    face_w = max(6, round(w * 0.39))
    slope = min(7, w//5)
    art, _ = image((max(TILE, ((face_w + 4 + TILE - 1)//TILE)*TILE), h))
    shading, _ = image(art.size)
    face_h = h - slope
    face = front.resize((face_w, face_h), Image.Resampling.NEAREST)
    for x in range(face_w):
        shift = round(x*slope/max(face_w-1, 1))
        strip = face.crop((x,0,x+1,face_h))
        art.paste(strip,(x + 1, shift))
        shading.paste((50,39,44,255),(x+3,shift,x+4,shift+face_h),strip.getchannel("A"))
    return Image.alpha_composite(shading, art)


# Floor dimensions are occupied columns × rows, drawn from the front orientation.
# Both facings use the same height and a floor anchor at the bottom centre.
FLOOR = (
    ("sorting_desk","Фотостол с лотками",4,2,20,lambda v:bench(v,"archive"),(ARCHIVE,)),
    ("vice_bench","Длинный верстак с тисками",7,2,32,lambda v:bench(v,"vice"),(WORKSHOP,)),
    ("timber_rack","Стойка с досками",4,2,52,timber_rack,(WORKSHOP,)),
    ("camera_table","Стол с разобранной камерой",3,3,22,lambda v:bench(v,"camera"),(WORKSHOP,)),
    ("box_tower","Высокая стопка коробок",3,2,34,lambda v:boxes(v,"tower"),(CLUTTER,)),
    ("low_crates","Низкие ящики",2,1,12,lambda v:boxes(v,"low"),(CLUTTER,)),
    ("open_print_box","Открытая коробка с фото",1,1,16,lambda v:boxes(v,"prints"),(ARCHIVE,CLUTTER)),
    ("fabric_rolls","Рулоны ткани",2,1,31,bolts,(CLUTTER,)),
    ("bedside_lamp","Тумба с лампой",1,1,29,bedside,(REFUGE,PHOTO_WALL)),
    ("cloth_screen","Тканевая ширма",3,1,25,quilted_screen,(REFUGE,)),
    ("tea_desk","Фотостол с альбомом и чаем",4,1,24,lambda v:bench(v,"tea"),(REFUGE,)),
    ("print_table","Стол для просмотра отпечатков",7,2,20,lambda v:bench(v,"print"),(PHOTO_WALL,)),
    ("archive_drawers","Низкая картотека с коробками",2,2,22,archive_module,(ARCHIVE,PHOTO_WALL)),
    ("compact_bench","Компактный верстак",3,2,32,lambda v:bench(v,"small"),(CLUTTER,REFUGE,PHOTO_WALL)),
    ("tripod_camera","Фотокамера на штативе",1,1,34,tripod,(PHOTO_WALL,)),
    ("rolled_plan","Рулон плана на подставке",2,1,12,rolled_plan,(PHOTO_WALL,)),
)
WALL = (
    ("pinboard","Доска с отпечатками",lambda:photographs("board"),(ARCHIVE,)),
    ("picture_light","Подсветка снимков",picture_light,(ARCHIVE,PHOTO_WALL)),
    ("tool_rail","Планка с инструментами",wall_tools,(WORKSHOP,CLUTTER)),
    ("corner_web","Угловая паутина",corner_web,(CLUTTER,)),
    ("bedside_photos","Два снимка у кровати",lambda:photographs("pair"),(REFUGE,)),
    ("photo_thread","Снимки особняка с красной нитью",lambda:photographs("thread"),(PHOTO_WALL,)),
    ("wall_lantern","Настенный фонарь",lantern,(ARCHIVE,WORKSHOP,CLUTTER,REFUGE,PHOTO_WALL)),
)
REUSE = {
    "archive_shelf": (ARCHIVE,),
    "card_index": (ARCHIVE,PHOTO_WALL),
    "workbench": (ARCHIVE,CLUTTER,REFUGE),
    "travel_case": (WORKSHOP,CLUTTER),
    "bar_stool": (WORKSHOP,REFUGE,PHOTO_WALL),
    "photo_desk": (ARCHIVE,CLUTTER),
}


def objects():
    for key,name,w,d,rise,paint,concepts in FLOOR:
        spec = Furniture(name,w,d,rise)
        views = {}
        for direction, side in (("front",False),("side",True)):
            cols, rows = spec.floor(side)
            art, draw = image((cols*TILE, rows*TILE + rise))
            paint(FurnitureView(draw,spec,side))
            views[direction] = art,(cols,rows)
        yield "objects",key,name,concepts,views,"new"
    mat = rug()
    yield "floor_objects","woven_rug","Плетёный ковёр",(REFUGE,),{
        "front":(mat,(2,2)), "side":(mat.transpose(Image.Transpose.ROTATE_270),(2,2))
    },"new"
    for key,name,paint,concepts in WALL:
        front = paint()
        yield "wall_objects",key,name,concepts,{
            direction:(art,None) for direction,art in (("front",front),("side",side_wall(front)))
        },"new"
    bed = FURNITURE["bed"]
    views = {}
    for direction, side in (("front",False),("side",True)):
        views[direction] = draw_furniture("bed",side,bed.frames-1),bed.floor(side)
    yield "objects","single_bed",bed.name,tuple(CONCEPTS),views,"existing"
    catalog = json.loads((ASSETS/"Props/Sprites/catalog.json").read_text())["objects"]
    for key,concepts in REUSE.items():
        entry = catalog[key]
        views = {}
        for direction, view in entry["views"].items():
            with Image.open(ASSETS/view["sprite"]) as sprite:
                views[direction] = sprite.convert("RGBA"),tuple(view["footprint"])
        yield "objects",key,entry["name"],concepts,views,"existing"


def grid_sprite(source):
    width, height = source.size
    cells = ((width+TILE-1)//TILE,(height+TILE-1)//TILE)
    canvas, _ = image(tuple(n*TILE for n in cells))
    off = ((canvas.width-width)//2,canvas.height-height)
    canvas.paste(source,off)
    return canvas,cells,off


def terrain():
    for i, name in enumerate(("Чистые доски","Доски со стыками","Сбитый лак","Доски у порога")):
        yield name,"floor",floor_tile("bedroom", i)
    for i,name in enumerate(("Потёртость у верстака","Пыль под коробками","Выцветший след под стеллажом","Царапины у фотостола")):
        art = floor_tile("bedroom", i)
        tint,_ = image(art.size)
        brush = ImageDraw.Draw(tint)
        rng = Random(107+i)
        color = ((173,139,112,68),(155,137,123,53),(170,136,109,42),(185,137,104,62))[i]
        for _ in range((9,18,17,7)[i]):
            x,y = rng.randrange(2,12),rng.randrange(2,14)
            brush.line((x,y,x+rng.randrange(1,4),y),fill=color)
        yield name,"floor",Image.alpha_composite(art,tint)
    for course, baseline in enumerate(("Верх стены", "Низ стены")):
        yield baseline,"wall",wall_face("attic", 0, course)
        art = wall_face("attic", 0, course)
        d = ImageDraw.Draw(art)
        d.line((10,2,9,5,11,8,10,11),fill="#342b33")
        d.line((11,3,10,5,12,8),fill="#6e534d")
        yield baseline+" · трещина","wall",art
    side = wall_top(("w", "e"))
    d = ImageDraw.Draw(side)
    d.rectangle((6,0,13,15),fill="#3e3338")
    d.line((6,0,6,15),fill="#211a21")
    d.line((12,0,12,15),fill="#524249")
    yield "Боковая стена","wall",side
    worn = side.copy()
    d = ImageDraw.Draw(worn)
    d.line((11,3,9,5,10,8,8,12),fill="#766360")
    d.line((10,3,8,5,9,8,7,12),fill="#282128")
    yield "Боковая стена · трещина","wall",worn
    for course, baseline in enumerate(("Верх стены", "Низ стены")):
        art = wall_face("attic", 0, course)
        d = ImageDraw.Draw(art)
        d.polygon(((4,4),(5,7),(4,9),(6,13),(9,12),(8,9),(10,6),(8,5)),fill="#877266")
        d.line((4,4,5,7,4,9,6,13),fill="#302831")
        d.line((8,5,10,6,8,9),fill="#a7896f")
        yield baseline+" · облупившиеся обои","wall",art


def write_tiles():
    tiles = list(terrain())
    columns = 8
    rows = (len(tiles)+columns-1)//columns
    atlas, _ = image((columns*TILE, rows*TILE))
    entries = []
    for i,(name,kind,sprite) in enumerate(tiles):
        x,y = (i%columns)*TILE,(i//columns)*TILE
        atlas.paste(sprite,(x,y))
        props = [{"name":"name","type":"string","value":name},{"name":"surface","type":"string","value":kind}]
        entries.append({"id":i,"properties":props})
        tile_file = PACK/"tiles"/f"{i:02}.png"
        tile_file.parent.mkdir(exist_ok=True)
        sprite.save(tile_file)
    atlas.save(PACK/"terrain.png")
    dump(PACK/"terrain.tsj", {
        "type":"tileset","name":"Комната Хоши","tilewidth":TILE,"tileheight":TILE,
        "columns":columns,"tilecount":len(tiles),"image":"terrain.png",
        "imagewidth":atlas.width,"imageheight":atlas.height,"tiles":entries,
    })
    return tiles


def write_assets():
    catalog = {
        "tile_size":TILE,"tileset":"terrain.tsj","concepts":CONCEPTS,
        "objects":{},"floor_objects":{},"wall_objects":{},
    }
    for group,key,name,concepts,variants,origin in objects():
        directory = PACK/group/key
        directory.mkdir(parents=True,exist_ok=True)
        dims = {}
        for view,(art,footprint) in variants.items():
            canvas, cells, offset = grid_sprite(art)
            if not art.getbbox():
                raise ValueError(f"{key} / {view} is blank")
            sprite = directory/f"{view}.png"
            canvas.save(sprite)
            dims[view] = {
                "sprite": sprite.relative_to(PACK).as_posix(), "size": list(canvas.size), "cells": list(cells),
                "native_size": list(art.size), "native_offset": list(offset), "footprint": footprint,
                "anchor_px": [canvas.width//2,canvas.height] if footprint else [0,0],
            }
        catalog[group][key] = {
            "name":name,"concepts":concepts,"origin":origin,"blocks_movement":group=="objects","views":dims,
        }
    dump(PACK/"catalog.json",catalog)
    return catalog


def asset_card(key, entry, group):
    views = []
    for direction,view in entry["views"].items():
        label = "Спереди" if direction == "front" else "Сбоку"
        width,height = view["size"]
        cols,rows = view["cells"]
        span = " × ".join(map(str,view["footprint"])) + " кл." if view["footprint"] else "на стене"
        url = "../../Assets/Mansion/Locations/Hoshi-Room/" + view["sprite"]
        views.append(f'<figure><a class="sprite" href="{url}"><img width="{width}" height="{height}" style="--sprite-width:{width*2}px" src="{url}" alt="{escape(entry["name"])} · {label}" loading="lazy"></a>'
                     f'<figcaption><strong>{label}</strong><br>Кадр {cols} × {rows} кл. · {width} × {height} px<br>'
                     f'{"Основание " if view["footprint"] else ""}{span}</figcaption></figure>')
    origin = "Из игры" if entry["origin"]=="existing" else "Новый"
    if group == "floor_objects":
        origin += " · проходной"
    choices = " · ".join(map(str,entry["concepts"]))
    tags = " ".join(map(str,entry["concepts"]))
    return f'<article class="card" id="{key}" data-concepts="{tags}"><h3>{escape(entry["name"])}</h3><p class="meta">{origin} · концепты {choices}</p><div class="views">{"".join(views)}</div></article>'


def write_preview(catalog, tiles):
    sections = []
    for title,group in (("Мебель и предметы на полу","objects"),("Напольный декор","floor_objects"),("Предметы на стенах","wall_objects")):
        cards = "".join(asset_card(key,entry,group) for key,entry in catalog[group].items())
        sections.append(f'<section><h2>{title}</h2><div class="cards">{cards}</div></section>')
    swatches = "".join(f'<figure><a href="../../Assets/Mansion/Locations/Hoshi-Room/tiles/{i:02}.png"><img width="16" height="16" src="../../Assets/Mansion/Locations/Hoshi-Room/tiles/{i:02}.png" alt="{name}"></a><figcaption>{name}</figcaption></figure>' for i,(name,_,_) in enumerate(tiles))
    options = '<option value="all">Все варианты</option>'+"".join(f'<option value="{i}">{escape(text)}</option>' for i,text in CONCEPTS.items())
    css = '''
    :root{color-scheme:dark;--bg:#181514;--fg:#f0e2d5;--line:#473b37;--dim:#d2bead;--accent:#f0b880}
    *{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--fg);font:16px/1.5 system-ui,sans-serif}
    main{max-width:1280px;width:calc(100% - 44px);margin:auto}header{padding:42px 0 15px}
    h1{font:500 clamp(2.4rem,5vw,5rem)/1 Georgia,serif;margin:13px 0 17px}
    h2{margin:24px 0 13px}h3{margin:0;font-size:1.04rem}p{color:var(--dim);margin:.5em 0;max-width:72ch}
    a{color:var(--accent);text-underline-offset:.2em}a:focus-visible,select:focus-visible{outline:2px solid var(--accent);outline-offset:3px}
    select{padding:7px;margin:9px 0 0 6px;font:inherit;max-width:100%}
    .cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(345px,100%),1fr));gap:12px}
    .card{padding:14px;border:1px solid var(--line);border-radius:8px;background:#231d1c}
    .meta{font-size:.77rem;margin:.25em 0 .65em;color:#d4ad8c}
    .views,.tiles{display:grid;gap:8px}.views{grid-template-columns:repeat(2,minmax(0,1fr))}
    figure{margin:0;min-width:0}img{image-rendering:pixelated;display:block;max-width:100%;height:auto}
    .sprite{height:clamp(148px,13vw,178px);display:flex;align-items:end;justify-content:center;padding:8px;
      background:repeating-conic-gradient(#292629 0% 25%,#332e31 0% 50%) 0 0/32px 32px;border:1px solid #474045}
    .sprite img{width:min(var(--sprite-width),100%);height:auto;max-height:100%;object-fit:contain;object-position:bottom}
    figcaption{font-size:.79rem;margin-top:5px;color:var(--dim)}
    .tiles{grid-template-columns:repeat(auto-fit,minmax(108px,1fr));margin-bottom:26px}
    .tiles figure{background:#241e1b;padding:9px}.tiles img{width:64px}
    footer{margin:28px 0 40px;color:var(--dim);font-size:.86rem}
    @media(max-width:500px){main{width:calc(100% - 24px)}header{padding-top:25px}select{margin-left:0}}
    '''
    doc = f'''<!doctype html><html lang="ru"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Спрайты комнаты Хоши</title><style>{css}</style></head>
<body><main><header><a href="index.html">Концепты и планы</a> · <a href="hoshi-room-sprites.zip">Скачать PNG, каталог и тайлсет для Tiled</a>
<h1>Спрайты комнаты Хоши</h1>
<p>Клетка 16 × 16 px. «Кадр» — полная ширина и высота прозрачного PNG. «Основание» — ширина и глубина объекта на полу. Для мебели и настенных объектов в каждой карточке два отдельных PNG.</p>
<label for="concept">Показать спрайты для концепта</label><select id="concept">{options}</select>
</header>{''.join(sections)}
<section><h2>Тайлы 16 × 16 px</h2><p><a href="../../Assets/Mansion/Locations/Hoshi-Room/terrain.png">Атлас PNG</a> · <a href="../../Assets/Mansion/Locations/Hoshi-Room/terrain.tsj">Тайлсет Tiled</a></p><div class="tiles">{swatches}</div></section>
<footer>Прозрачные поля для полноразмерной сетки отмечены в <a href="../../Assets/Mansion/Locations/Hoshi-Room/catalog.json">каталоге JSON</a>. Точка опоры напольных объектов — центр нижнего края кадра. <a href="../../Assets/Mansion/Locations/Hoshi-Room/placements.json">Координаты пяти расстановок</a>.</footer>
</main><script>
const select=document.querySelector('#concept');
function filterSprites() {{
    for (const card of document.querySelectorAll('[data-concepts]')) {{
        card.hidden = select.value !== 'all' && !card.dataset.concepts.split(' ').includes(select.value);
    }}
    for (const section of document.querySelectorAll('section:has(.cards)')) {{
        section.hidden = !section.querySelector('.card:not([hidden])');
    }}
}}
const concept = new URLSearchParams(location.search).get('concept');
if ([...select.options].some(option => option.value === concept)) select.value = concept;
select.addEventListener('change', filterSprites);
filterSprites();
</script></body></html>'''
    (PREVIEW/"sprites.html").write_text(doc)


def write_contact_sheets(catalog, tiles):
    regular = ROOT/"Assets/Fonts/Montserrat-Regular.ttf"
    title_font = ImageFont.truetype(regular, 26)
    label_font = ImageFont.truetype(regular, 17)
    size_font = ImageFont.truetype(regular, 15)
    for filename,title,groups in (
        ("floor-sprites","Комната Хоши · на полу",("objects","floor_objects")),
        ("wall-sprites","Комната Хоши · на стене",("wall_objects",)),
    ):
        entries = [item for group in groups for item in catalog[group].values()]
        columns, w, h = 3, 430, 225
        rows = (len(entries)+columns-1)//columns
        sheet = Image.new("RGB",(columns*w+32, rows*h+80),"#181514")
        draw = ImageDraw.Draw(sheet)
        draw.text((18,14),title,font=title_font,fill="#f0e2d5")
        for i,item in enumerate(entries):
            x = i%columns*w + 16
            y = i//columns*h + 57
            draw.rounded_rectangle((x,y,x+w-8,y+h-8),radius=6,fill="#27201e",outline="#594840")
            draw.text((x+10,y+8),item["name"],font=label_font,fill="#f0e2d5")
            for j,(direction,view) in enumerate(item["views"].items()):
                box_x = x+10+j*205
                box_y = y+36
                draw.rectangle((box_x,box_y,box_x+194,box_y+131),fill="#312c31")
                with Image.open(PACK/view["sprite"]) as art:
                    zoom = min(3, 192 / art.width, 128 / art.height)
                    px = art.resize((round(art.width*zoom),round(art.height*zoom)),Image.Resampling.NEAREST)
                    art_x,art_y = box_x+(195-px.width)//2,box_y+129-px.height
                    cols,rows = view["cells"]
                    for col in range(cols+1):
                        grid_x = art_x + round(col*px.width/cols)
                        draw.line((grid_x,art_y,grid_x,art_y+px.height),fill="#51454a")
                    for row in range(rows+1):
                        grid_y = art_y + round(row*px.height/rows)
                        draw.line((art_x,grid_y,art_x+px.width,grid_y),fill="#51454a")
                    sheet.paste(px,(art_x,art_y),px)
                cells = " × ".join(map(str,view["cells"]))
                label = "Спереди" if direction=="front" else "Сбоку"
                draw.text((box_x,box_y+139),f"{label} · кадр {cells}",font=size_font,fill="#e1c4aa")
                if view["footprint"]:
                    base = " × ".join(map(str,view["footprint"]))
                    draw.text((box_x,box_y+159),f"Основание {base}",font=size_font,fill="#d1bbab")
        sheet.save(PREVIEW/f"{filename}.png")

    sheet = Image.new("RGB",(1356,298),"#181514")
    draw = ImageDraw.Draw(sheet)
    draw.text((18,12),"Комната Хоши · тайлы 16 × 16 px",font=title_font,fill="#f0e2d5")
    for i,(name,_,tile) in enumerate(tiles):
        x,y = i%8*167+16,i//8*114+52
        enlarged = tile.resize((64,64),Image.Resampling.NEAREST)
        sheet.paste(enlarged,(x,y),enlarged)
        lines = [""]
        for word in name.split():
            candidate = " ".join((lines[-1],word)).lstrip()
            if draw.textlength(candidate,font=size_font) > 146 and lines[-1]:
                lines.append(word)
            else:
                lines[-1] = candidate
        for j,line in enumerate(lines):
            draw.text((x,y+66+j*14),line,font=size_font,fill="#d5bcaa")
    sheet.save(PREVIEW/"tiles-preview.png")


def write_palette(catalog, tiles):
    def opaque_colors(art):
        return {pixel[:3] for _, pixel in art.getcolors(art.width * art.height) if pixel[3]}

    colors = set().union(*(opaque_colors(art) for _, _, art in tiles))
    for group in ("objects", "floor_objects", "wall_objects"):
        for item in catalog[group].values():
            for view in item["views"].values():
                with Image.open(PACK / view["sprite"]) as art:
                    colors.update(opaque_colors(art))
    palette = "GIMP Palette\nName: Hoshi room\nColumns: 8\n"
    palette += "".join(f"{r:3} {g:3} {b:3}\n" for r, g, b in sorted(colors))
    (ASSETS / "Palettes/hoshi_room.gpl").write_text(palette)


def main():
    PACK.mkdir(exist_ok=True)
    PREVIEW.mkdir(parents=True,exist_ok=True)
    catalog = write_assets()
    tiles = write_tiles()
    write_palette(catalog, tiles)
    write_preview(catalog,tiles)
    write_contact_sheets(catalog,tiles)
    with ZipFile(PREVIEW/"hoshi-room-sprites.zip", "w",compression=ZIP_DEFLATED) as archive:
        for file in sorted(PACK.rglob("*")):
            if file.is_file():
                archive.write(file, file.relative_to(PACK.parent))
    print(f"Готово: {sum(len(catalog[g]) for g in ('objects','floor_objects','wall_objects'))} объектов, {len(tiles)} тайлов.")


if __name__ == "__main__":
    main()
