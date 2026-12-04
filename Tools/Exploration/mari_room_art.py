"""Native 16 px art for the five upstairs Mari room concepts."""

from random import Random

from PIL import Image, ImageDraw

from mari_wing_art import Furniture, FurnitureView, TILE, chair, image

INK = '#221d29'
SHADOW = '#332631'
WALNUT = '#563a37'
WOOD = '#704d40'
EDGE = '#9b7052'
GOLD = '#c49b67'
GOLD_DARK = '#8c634f'
PAPER = '#c4ae8f'
LIGHT = '#efd6a2'
WINE = '#6e424e'
ROSE = '#a16170'
ROSE_LIGHT = '#c88989'
INDIGO = '#384761'
BLUE = '#5f7089'
GLASS = '#547785'
GLASS_LIGHT = '#9db9b6'
MOSS = '#556655'
LEAF = '#849375'
CLOTH = '#8a7680'


def boards(index):
    """The seams continue across tile boundaries in a staggered 2-tile repeat."""
    rng = Random(231 + index)
    art = Image.new('RGBA', (TILE, TILE), '#342631')
    draw = ImageDraw.Draw(art)
    palette = ('#49343b', '#4c3640', '#503941', '#47323a')
    for course in range(4):
        y = course * 4
        color = palette[(course + (index // 4)) % len(palette)]
        draw.rectangle((0, y + 1, 15, y + 3), fill=color)
        draw.line((0, y + 1, 15, y + 1), fill='#5c4247')
        joint = (3 + 9 * course) % 29
        if 16 * (index % 2) <= joint < 16 * (index % 2 + 1):
            x = joint - 16 * (index % 2)
            draw.line((x, y + 1, x, y + 3), fill='#342631')
        for _ in range(2):
            x = rng.randrange(1, 12)
            draw.line((x, y + rng.choice((2, 3)), x + rng.randrange(1, 4), y + 2), fill=palette[(course + 3) % 4])
    if index in (2, 3):
        draw.line(((4, 10), (6, 10), (8, 9), (10, 9)), fill='#73514c')
    elif index in (4, 5):
        draw.line(((3, 5), (7, 5), (9, 6), (8, 9), (10, 10)), fill='#3c2b35')
        draw.line((4, 8, 7, 8), fill='#574141')
    elif index in (6, 7):
        for y in (1, 5, 9, 13):
            draw.line((0, y, 15, y), fill='#714d43')
            draw.point((2, y + 1), fill='#9a6b55')
    return art


def wallpaper(condition, side):
    art = Image.new('RGBA', (TILE, TILE), '#413242' if side else '#614958')
    d = ImageDraw.Draw(art)
    for x in (0, 8):
        d.line((x, 0, x, 15), fill='#352836' if side else '#4c394b')
        d.line((x + 1, 0, x + 1, 15), fill='#543e4a' if side else '#755965')
        d.line(((x+4, 4), (x+5, 6), (x+4, 8), (x+3, 6)), fill='#5b4454' if side else '#846470')
        d.point((x+4, 12), fill='#765967' if side else '#a37c80')
    if condition == 1:
        d.polygon(((8, 2), (13, 1), (12, 4), (14, 8), (11, 12), (9, 10), (10, 6)), fill='#605256' if side else '#90817e', outline='#4c3844')
        d.line((10, 3, 12, 2), fill='#ab9490')
    if condition == 2:
        d.polygon(((1, 12), (4, 10), (7, 12), (12, 11), (15, 13), (15, 15), (1, 15)), fill='#4a394a')
        d.point(((5, 8), (12, 10), (11, 14)), fill='#71555e')
    if condition == 3:
        d.line(((2, 1), (5, 5), (4, 8), (10, 12), (11, 15)), fill='#362937')
        d.line((5, 8, 7, 9), fill='#a07a7a')
    return art


def panelling(condition, side):
    art = Image.new('RGBA', (TILE, TILE), '#3e2e37' if side else WALNUT)
    d = ImageDraw.Draw(art)
    d.rectangle((1, 2, 14, 12), fill='#46323a' if side else '#61413b', outline=SHADOW)
    d.line((2, 3, 13, 3), fill='#674b48' if side else EDGE)
    d.line((2, 4, 2, 11), fill='#5c4245' if side else WOOD)
    d.line((0, 0, 15, 0), fill='#715453' if side else EDGE)
    d.line((0, 13, 15, 13), fill='#654951' if side else '#8a6152')
    d.line((0, 15, 15, 15), fill=INK)
    if condition == 1:
        d.line(((6, 8), (9, 8), (11, 6)), fill='#9b7264')
    elif condition == 2:
        d.ellipse((9, 8, 14, 12), fill='#47343a')
    elif condition == 3:
        d.polygon(((13, 3), (15, 2), (15, 8), (12, 7)), fill='#2e2430')
        d.line((12, 6, 13, 7), fill='#a07a62')
    return art


def trim(kind):
    art, d = image((TILE, TILE))
    if kind == 'cornice':
        d.rectangle((0, 0, 15, 15), fill='#362a37')
        for y, color in ((1, '#604454'), (4, '#795962'), (6, '#997476'), (7, '#554050'), (12, '#231d28'), (15, '#483745')):
            d.line((0, y, 15, y), fill=color)
    elif kind == 'base':
        d.rectangle((0, 3, 15, 12), fill=SHADOW)
        for y, color in ((4, EDGE), (6, WOOD), (10, '#4b3538'), (12, INK)):
            d.line((0, y, 15, y), fill=color)
    elif kind == 'threshold':
        d.rectangle((0, 3, 15, 12), fill=INK)
        d.rectangle((0, 4, 15, 11), fill=WOOD)
        d.line((0, 4, 15, 4), fill=GOLD_DARK)
        d.line((0, 6, 15, 6), fill=EDGE)
        d.line((0, 9, 15, 9), fill=WALNUT)
        d.point((8, 8), fill=GOLD)
    else:
        d.rectangle((0, 0, 15, 15), fill='#533736')
        d.line((0, 0, 15, 0), fill='#7c503e')
        d.line((0, 13, 15, 13), fill=INK)
        d.line((0, 14, 15, 14), fill=EDGE)
        d.line((2, 4, 11, 4), fill='#664238')
    return art


def carpet_tile(color, shape):
    field, thread, shade = ((WINE, '#b7826d', '#4b2d42') if color == 'wine' else (INDIGO, '#858790', '#272b46'))
    art = Image.new('RGBA', (TILE, TILE), field)
    d = ImageDraw.Draw(art)
    for x, y in ((2, 7), (6, 3), (12, 10), (9, 14)):
        d.point((x, y), fill=shade)
    if shape == 'centre':
        d.polygon(((4, 7), (7, 4), (10, 7), (7, 10)), outline=thread)
        d.point((7, 7), fill=thread)
    if shape in ('edge', 'corner'):
        d.rectangle((0, 0, 15, 2), fill=shade)
        d.line((0, 3, 15, 3), fill=thread)
        d.line((0, 5, 15, 5), fill=shade)
        for x in (2, 8, 14):
            d.point((x, 4), fill=thread)
    if shape == 'corner':
        d.rectangle((0, 0, 2, 15), fill=shade)
        d.line((3, 3, 3, 15), fill=thread)
        d.line((5, 5, 5, 15), fill=shade)
        for y in (8, 14):
            d.point((4, y), fill=thread)
    if shape == 'tassels':
        d.rectangle((0, 0, 15, 6), fill=(0, 0, 0, 0))
        for x in range(1, 16, 2):
            d.line((x, 4 + x % 3, x, 7), fill=thread)
        d.line((0, 8, 15, 8), fill=thread)
        d.line((0, 10, 15, 10), fill=shade)
    return art


def terrain_entries():
    conditions = ('plain', 'worn', 'damp', 'split')
    board_names = ('plain_a', 'plain_b', 'worn_a', 'worn_b', 'stained_a', 'stained_b', 'repaired_a', 'repaired_b')
    for side in (False, True):
        for index, name in enumerate(board_names):
            art = boards(index)
            yield 'floor', name, 'side' if side else 'front', art.transpose(Image.Transpose.ROTATE_270) if side else art
    for kind, render in (('wallpaper', wallpaper), ('panelling', panelling)):
        for side in (False, True):
            for i, name in enumerate(conditions):
                yield kind, name, 'side' if side else 'front', render(i, side)
    for kind in ('cornice', 'base', 'threshold', 'stair_edge'):
        art = trim(kind)
        yield 'trim', kind, 'front', art
        yield 'trim', kind, 'side', art.transpose(Image.Transpose.ROTATE_270)
    for color in ('wine', 'blue'):
        for shape in ('centre', 'edge', 'corner', 'tassels'):
            yield 'carpet', f'{color}_{shape}', 'rotatable', carpet_tile(color, shape)


def cards(view, x, y, top, count):
    for i, (dx, dy) in enumerate(((0, 1), (4, 0), (7, 3))[:count]):
        a, b = x + dx, y + dy
        view.surface((a, b, a + 5, b + 7), top, PAPER, GOLD_DARK)
        view.surface((a + 2, b + 2 + i % 2, a + 3, b + 4 + i % 2), top, WINE)


def lamp(view, x, y, top):
    view.oval((x-3, y-2, x+4, y+3), top, GOLD_DARK, INK)
    a, b = view.bounds((x, y, x+1, y+1), top)[:2]
    d = view.draw
    d.line((a, b, a, b-9), fill=GOLD, width=2)
    d.polygon(((a-2,b-14), (a+3,b-14), (a+5,b-8), (a-4,b-8)), fill=GOLD, outline=WALNUT)
    d.line((a-2,b-9,a+3,b-9), fill=LIGHT)
    d.point((a,b-12), fill=LIGHT)


def table_top(view, top, cloth=None):
    width, depth = view.width, view.depth
    for x, y in ((3, 3), (width-6, 3), (3, depth-6), (width-6, depth-6)):
        view.block((x, y, x+3, y+3), 0, top, EDGE, WALNUT)
    view.block((1, 1, width-1, depth-1), top-4, top, EDGE, WALNUT)
    view.surface((3, 3, width-3, depth-3), top, WOOD)
    if cloth:
        view.surface((4, 4, width-4, depth-4), top, cloth, GOLD_DARK)
        view.surface((6, 6, width-6, depth-6), top, cloth, '#8e6269')


def card_table(view, unfinished=False):
    top = 13
    table_top(view, top, WINE if not unfinished else '#73515b')
    cards(view, 18, 11, top + 1, 3)
    lamp(view, 10 if unfinished else 37, 8, top)
    for x, y in ((33, 17), (35, 18), (34, 20)) if unfinished else ((11, 13), (12, 16), (13, 20), (35, 20)):
        view.oval((x, y, x+3, y+3), top, GOLD if x % 2 else '#987483', SHADOW)
    if unfinished:
        view.surface((31, 10, 38, 15), top + 1, INDIGO, PAPER)
        view.polygon(((5, 25), (11, 24), (15, 27), (7, 28)), top, '#4f3d4d')


def velvet_chair(view, slate):
    chair(view)
    seat_color, highlight = ((INDIGO, BLUE) if slate else (WINE, ROSE))
    view.surface((3, 6, 13, 13), 7, seat_color, INK)
    view.surface((4, 7, 12, 11), 7, highlight)
    if not view.side:
        a, b, _, _ = view.bounds((4, 3, 12, 5), 16)
        view.draw.rectangle((a, b, a+7, b+5), fill=seat_color, outline=INK)
        view.draw.line((a+1, b+1, a+6, b+1), fill=highlight)


def cabinet(view, style):
    w, z, top = view.width, view.depth, view.rise - 3
    for x in (3, w-6):
        for y in (3, z-6):
            view.block((x,y,x+3,y+3), 0, 4, WOOD, WALNUT)
    body = (2, 2, w-2, z-2)
    view.block(body, 3, top, WOOD, WALNUT)
    view.block((1, 1, w-1, z-1), top-1, top+2, EDGE, WALNUT)
    view.surface((3, 2, w-3, z-3), top+2, WOOD)
    l, _, r, f = view.bounds(body, top)
    d = view.draw
    if style == 'cards':
        view.surface((9, 4, 20, 10), top+3, WINE, GOLD_DARK)
        if view.side:
            d.rectangle((l+2, f+3, r-2, f+top-6), outline=GOLD_DARK)
            return
        for y in (f+3, f+9):
            for x in (l+2, l+12, l+22, l+32):
                d.rectangle((x, y, x+8, y+5), fill=WOOD, outline=SHADOW)
                d.line((x+3, y+2, x+5, y+2), fill=GOLD)
        return
    if style == 'nightstand':
        d.rectangle((l+1, f+4, r-1, f+top-5), outline=SHADOW)
        if not view.side:
            d.line((l+4, f+8, r-4, f+8), fill=GOLD)
        view.surface((4, 5, 11, 10), top+3, INDIGO, GOLD_DARK)
        return
    if view.side:
        d.rectangle((l+2, f+4, r-2, f+top-6), fill='#60463e', outline=EDGE)
        d.line((l+4,f+6,l+4,f+top-8), fill=GOLD_DARK)
        return
    for x in (l+3, l+23):
        d.polygon(((x,f+9), (x+4,f+5), (x+14,f+5), (x+18,f+9), (x+18,f+top-7), (x,f+top-7)), fill=WOOD, outline=INK)
        d.line((x+2,f+13,x+2,f+top-9), fill=GOLD_DARK)
    for x in (l+19, l+24):
        d.line((x, f+top//2-1, x, f+top//2+2), fill=GOLD)


def book_on(view, x, y, top):
    view.polygon(((x,y), (x+6,y+1), (x+13,y), (x+13,y+8), (x+6,y+10), (x,y+8)), top, PAPER, GOLD_DARK)
    view.surface((x+6,y+1,x+7,y+9), top, WALNUT)
    for j in (3, 5, 7):
        view.surface((x+1,y+j,x+5,y+j+1), top, '#8a7969')
        view.surface((x+8,y+j,x+11,y+j+1), top, '#8a7969')
    view.surface((x+9,y+3,x+11,y+5), top, ROSE)


def vase(view, x, y, top):
    a, b = view.bounds((x,y,x+1,y+1), top)[:2]
    d = view.draw
    d.ellipse((a-4,b-5,a+4,b+2), fill='#536873', outline=INK)
    d.line((a-2,b-3,a-2,b), fill=GLASS_LIGHT)
    d.line((a-2,b-6,a+2,b-6), fill=BLUE)
    for dx, dy in ((-4, 13), (0, 17), (5, 11)):
        d.line((a,b-5,a+dx,b-dy), fill=LEAF)
        d.ellipse((a+dx-2,b-dy-2,a+dx+2,b-dy+1), fill=ROSE, outline=WINE)
        d.point((a+dx,b-dy-1), fill=ROSE_LIGHT)
    d.point((a-3,b-8), fill=MOSS)


def botanical_desk(view):
    top = 16
    table_top(view, top)
    book_on(view, 17, 15, top+1)
    vase(view, 37, 7, top)
    view.polygon(((8,8),(9,10),(12,13),(10,13),(7,10)), top+1, '#a18e78', SHADOW)
    for x in (8, 11):
        view.oval((x, 12, x+3, 15), top+1, GOLD, WALNUT)
    view.surface((32,17,40,18), top+1, MOSS)
    view.surface((37,16,39,19), top+1, ROSE)


def plant_stand(view):
    table_top(view, 12)
    vase(view, 15, 15, 12)
    view.oval((19, 17, 27, 24), 12, '#995e52', WALNUT)
    view.oval((20, 18, 26, 22), 14, '#40353a', GOLD_DARK)
    for x, y in ((20,18), (23,17), (25,20)):
        view.oval((x,y,x+3,y+3), 15, MOSS, LEAF)


def rose_stand(view):
    view.block((4,3,12,13), 0, 4, EDGE, WALNUT)
    view.block((6,5,10,9), 4, 13, WOOD, WALNUT)
    view.block((2,2,14,12), 13, 15, EDGE, WALNUT)
    vase(view, 8, 7, 15)


def stool(view):
    for x, y in ((3, 3), (9, 3), (3, 10), (9, 10)):
        view.block((x, y, x+3, y+3), 0, 10, EDGE, WALNUT)
    view.oval((1, 1, 15, 15), 10, WINE, INK)
    view.oval((3, 3, 13, 13), 11, ROSE, GOLD_DARK)
    view.oval((5, 4, 11, 7), 11, '#b77779')


def folding_screen(view):
    panels = ((2,5,16), (16,8,31), (31,5,46))
    ordered = reversed(panels) if view.side else panels
    for left, y, right in ordered:
        view.block((left,y,right,y+3), 2, 28, GOLD_DARK, WINE)
        x, _, r, b = view.bounds((left,y,right,y+3), 28)
        d = view.draw
        d.line((x,b+2,x,b+26), fill=EDGE)
        d.line((r,b+2,r,b+26), fill=SHADOW)
        if not view.side:
            d.rounded_rectangle((x+2,b+4,r-2,b+22), radius=3, outline=GOLD)
            c = (x+r)//2
            d.polygon(((c,b+8),(c+3,b+13),(c,b+18),(c-3,b+13)), outline=ROSE)
            d.point((c,b+13), fill=GOLD)
        else:
            d.line((x+1,b+3,x+1,b+24),fill=ROSE)


def vanity(view):
    top = 17
    table_top(view, top)
    d = view.draw
    x, _, r, b = view.bounds((3, 3, 45, 28), top)
    d.line((x+1,b+4,r-1,b+4), fill=GOLD_DARK)
    if not view.side:
        for a in (x+5, x+17, x+30):
            d.rectangle((a,b+4,a+8,b+8), fill=WALNUT, outline=SHADOW)
            d.point((a+4,b+6), fill=GOLD)
    view.oval((7,9,16,19), top+1, PAPER, GOLD_DARK)
    view.oval((10,11,14,16), top+1, '#6d8390')
    for x,y,color in ((31,8,INDIGO),(36,12,WINE),(30,17,MOSS)):
        view.block((x,y,x+4,y+4), top, top+5, PAPER, color)
    view.surface((20,19,29,25), top+1, CLOTH, ROSE)


def trunk(view):
    view.block((1, 2, 31, 15), 0, 10, WOOD, WALNUT)
    view.block((2, 2, 30, 14), 9, 13, '#87634f', WOOD)
    for x in (6, 24):
        view.surface((x, 3, x+2, 14), 13, GOLD_DARK)
    a, _, b, f = view.bounds((1, 2, 31, 15), 10)
    d = view.draw
    d.line((a+1, f+1, b-1, f+1), fill=EDGE)
    if not view.side:
        d.rectangle((a+13,f+2,a+17,f+5), fill=GOLD, outline=GOLD_DARK)
    else:
        d.line((a+3,f+5,b-3,f+5), fill=GOLD_DARK)
    view.polygon(((18,5), (22,6), (22,10), (19,10)), 14, PAPER, GOLD_DARK)


def console(view):
    top = 16
    table_top(view, top, '#765054')
    cards(view, 13, 5, top+1, 2)
    view.oval((5,5,11,11), top+1, ROSE, WINE)


def secretary(view):
    w, z = view.width, view.depth
    top = 24
    for x in (2, 47):
        body = (x,2,x+15,z-2)
        view.block(body, 0, top, WOOD, WALNUT)
        a, _, r, b = view.bounds(body, top)
        if view.side:
            view.draw.rectangle((a+2,b+4,r-2,b+18), outline=EDGE)
        else:
            for dy in (4, 10, 16):
                view.draw.rectangle((a+1,b+dy,r-1,b+dy+4), fill=WOOD, outline=SHADOW)
                view.draw.line((a+5,b+dy+2,a+9,b+dy+2), fill=GOLD)
    view.block((1,1,w-1,z-1), top-4, top, EDGE, WALNUT)
    view.surface((3,4,w-3,z-3),top,WOOD)
    view.block((4,1,w-4,6),top,top+9,EDGE,WALNUT)
    view.surface((17,9,49,26),top,INDIGO,GOLD_DARK)
    book_on(view, 37, 15, top+1)
    view.block((15,9,26,17),top,top+4,GOLD_DARK,WINE)
    view.surface((16,10,25,16),top+4,WINE,GOLD)
    lamp(view, 32, 8, top)


def bookcase(view):
    w, z, top = view.width, view.depth, 31
    body = (2,2,w-2,z-2)
    view.block(body, 0, top, WOOD, WALNUT)
    view.block((1,1,w-1,z-1), top-2, top+2, EDGE, WALNUT)
    a, _, r, b = view.bounds(body, top)
    d = view.draw
    if view.side:
        d.rectangle((a+2,b+4,r-2,b+26), fill='#62453f', outline=GOLD_DARK)
        d.line((a+4,b+6,a+4,b+23), fill=EDGE)
        return
    tones = (INDIGO, WINE, '#9d785d', MOSS, BLUE)
    for bay in (a+3,a+32):
        for row in (b+4,b+12,b+20):
            d.rectangle((bay,row,bay+24,row+7),fill=SHADOW,outline=INK)
            for i,x in enumerate(range(bay+2,bay+23,4)):
                d.rectangle((x,row+1+(i+row)%3,x+2,row+6),fill=tones[(i+bay+row)%5])
                d.point((x+1,row+5),fill=GOLD_DARK)
            d.line((bay,row+7,bay+24,row+7),fill=EDGE)


def armchair(view):
    view.block((2, 3, 30, 30), 0, 8, WOOD, WALNUT)
    view.block((4, 3, 28, 8), 8, 26, BLUE, INDIGO)
    view.block((6,8,26,25),7,12,BLUE,INDIGO)
    view.surface((8,10,24,23),12,'#637287',INDIGO)
    for x in (3, 25):
        view.block((x,7,x+4,26),8,17,BLUE,'#354554')
    view.polygon(((14,12),(21,10),(25,13),(24,22),(18,24),(12,21)), 13, '#9c877f', WALNUT)
    view.surface((19,15,21,21),13,CLOTH)


def reading_table(view):
    top = 12
    view.block((5,5,11,11),0,top,GOLD_DARK,WALNUT)
    view.oval((1,1,15,15),top,WOOD,INK)
    view.oval((3,3,13,13),top,EDGE,WALNUT)
    view.surface((4,5,9,11),top+1,INDIGO,GOLD_DARK)
    view.oval((9,5,13,9),top+1,PAPER,SHADOW)


def covered(view):
    width, depth, top = view.width, view.depth, 22
    table_top(view, top)
    mantle = ((2,4),(27,2),(31,16),(28,29),(18,28),(13,30),(4,26),(1,14))
    view.polygon(mantle, top+1, '#aa928b', WALNUT)
    l, _, r, front = view.bounds((2,2,width-2,depth-2), top)
    d = view.draw
    d.polygon(((l,front-5),(r,front-4),(r-1,front+12),(r-8,front+15),(l+10,front+13),(l+3,front+15)), fill=CLOTH, outline=SHADOW)
    for i, color in ((5,'#c0a99b'),(10,'#6a5360'),(18,'#b39a93'),(23,'#665360')):
        d.line(((l+i,front-6),(l+i-1,front+5),(l+i+1,front+11)), fill=color)


def rug(width, depth, blue):
    art, d = image((width*TILE, depth*TILE))
    w, h = art.size
    field, thread, shade = ((INDIGO, '#858790', '#272b46') if blue else (WINE, '#b7826d', '#4b2d42'))
    d.rectangle((1, 3, w-2, h-4), fill=field, outline=shade)
    d.rectangle((3, 5, w-4, h-6), outline=thread)
    d.rectangle((6, 8, w-7, h-9), outline=shade)
    for x in range(2, w-2, 3):
        d.line((x, 1, x, 3), fill=thread)
        d.line((x, h-4, x, h-2), fill=thread)
    for y in range(13, h-11, 12):
        for x in range(13, w-10, 12):
            d.point(((x-2,y),(x+2,y),(x,y-2),(x,y+2)), fill=thread)
            d.point((x,y), fill=shade)
    c, m = w//2, h//2
    for dx, dy in ((11,15),(8,11),(4,6)):
        d.polygon(((c,m-dy),(c+dx,m),(c,m+dy),(c-dx,m)), outline=shade if dx==8 else thread)
    return art


def damaged_boards():
    art, d = image((48, 32))
    holes = (
        ((4,10),(7,6),(15,8),(20,7),(23,11),(20,15),(16,16),(15,19),(10,16),(8,17)),
        ((25,15),(31,12),(37,13),(43,18),(43,21),(37,23),(33,27),(28,25),(29,21),(24,20)),
    )
    for shape in holes:
        d.polygon(tuple((x,y+2) for x,y in shape), fill='#513541')
        d.polygon(shape, fill='#25212a', outline='#785349')
    for path in (((4,11),(2,9),(1,9)), ((10,17),(7,21),(3,21)), ((23,12),(25,12),(27,9)), ((32,26),(30,28),(22,28))):
        d.line(path, fill='#392630')
    for x, y in ((7,6),(10,10),(19,14),(29,15),(35,18),(40,22),(11,19),(33,25)):
        d.line(((x,y),(x+2,y-2),(x+4,y-2)), fill=EDGE)
    return art


def repaired_boards():
    art, d = image((48, 32))
    for left, y, right in ((10,4,36),(5,8,36),(5,12,43),(5,16,43),(11,20,45),(21,24,45)):
        d.rectangle((left,y,right,y+3), fill='#775244', outline=WALNUT)
        d.line((left+1,y+1,right-1,y+1), fill=EDGE)
        d.point((left+2,y+2), fill='#3c2b33')
        d.point((right-2,y+2), fill='#3c2b33')
    return art


def spare_planks():
    art, d = image((32, 16))
    for left, y, right in ((4,4,27),(2,8,29),(6,11,25)):
        d.polygon(((left,y),(right,y-2),(right+1,y+1),(left+1,y+3)), fill=WOOD, outline=SHADOW)
        d.line((left+2,y+1,right-1,y-1), fill=EDGE)
        d.point((right-4,y), fill=GOLD_DARK)
    return art


def rolled_rug():
    art, d = image((32, 16))
    d.rounded_rectangle((1, 3, 30, 13), radius=3, fill=INDIGO, outline=INK)
    d.line((4, 4, 26, 4), fill=BLUE)
    d.line((4, 10, 26, 10), fill='#35314a')
    for x in (8, 24):
        d.line((x, 4, x, 12), fill=GOLD_DARK, width=2)
        d.point((x, 6), fill=GOLD)
    d.ellipse((25, 4, 30, 12), fill='#496076', outline=SHADOW)
    d.arc((26, 6, 29, 11), 0, 315, fill=GOLD_DARK)
    return art


def window(art, d, side):
    w, h = art.size
    if side:
        d.rectangle((4, 1, 14, h-2), fill='#2d313f', outline=INK)
        for y in (3, 18, 33):
            d.rectangle((6,y,12,y+11),fill=GLASS,outline='#364557')
            d.line((7,y+1,7,y+9),fill=GLASS_LIGHT)
            d.point((10,y+3),fill='#bbc5ba')
        d.line((13,2,13,h-3),fill='#62687a')
        d.line((4,2,4,h-3),fill=GOLD_DARK)
        return
    d.rounded_rectangle((2,2,w-3,h-3), radius=4, fill=WALNUT, outline=INK)
    d.rounded_rectangle((4,3,w-5,h-5), radius=3, outline=EDGE)
    for x in (6,18,30):
        d.rectangle((x,6,x+10,25),fill='#3a5567',outline=SHADOW)
        d.rectangle((x+1,7,x+9,14),fill=GLASS)
        d.rectangle((x+1,16,x+9,24),fill='#4c6b7b')
        d.line((x+2,12,x+6,8),fill=GLASS_LIGHT)
        d.line((x+3,23,x+8,18),fill='#758e98')
    d.rectangle((1,27,w-2,30),fill=WALNUT,outline=INK)
    d.line((3,27,w-4,27),fill=GOLD_DARK)


def sconce(art, d, side, lit):
    if side:
        d.line((3, 4, 3, 14), fill=SHADOW, width=3)
        d.line(((4, 12), (7, 12), (10, 9)), fill=GOLD_DARK, width=2)
        c = 10
    else:
        d.ellipse((4,5,11,14), fill=WALNUT, outline=INK)
        d.line(((5,10),(7,13),(10,10)), fill=GOLD_DARK)
        c = 8
    d.polygon(((c-3,8),(c+3,8),(c+2,10),(c-2,10)),fill=GOLD,outline=WALNUT)
    d.line((c,4,c,8), fill=PAPER, width=2)
    if lit:
        d.polygon(((c,0),(c+2,4),(c,6),(c-1,4)),fill='#d8995d')
        d.point((c,3),fill=LIGHT)
    else:
        d.point((c,3),fill=INK)


def wall_frame(art, d, side, subject):
    w, h = art.size
    if side:
        d.polygon(((3,4),(8,2),(12,4),(12,h-5),(7,h-3),(3,h-5)), fill=WALNUT, outline=INK)
        d.line((8,4,8,h-5),fill=GOLD_DARK)
        d.line((10,6,10,h-7),fill=GLASS if subject != 'portrait' else ROSE)
        d.point((9,4),fill=GOLD)
        return
    if subject == 'portrait':
        d.ellipse((1,2,w-2,h-3),fill=WALNUT,outline=INK)
        d.ellipse((3,5,w-4,h-6),fill=WINE,outline=GOLD)
        d.line(((6,23),(8,15),(9,14)),fill=LEAF)
        d.ellipse((5,11,10,16),fill=ROSE,outline=WALNUT)
        d.point((7,13),fill=ROSE_LIGHT)
        return
    d.rectangle((2,2,w-3,h-3),fill=WALNUT,outline=INK)
    d.rectangle((4,4,w-5,h-5),fill=PAPER,outline=GOLD_DARK)
    d.rectangle((6,6,w-7,h-7),fill='#a18d76',outline='#8a7567')
    for x,y in ((10,10),(20,11),(15,16)):
        d.line((x+1,y+2,x-1,y+9),fill=MOSS)
        d.point((x+2,y+5),fill=LEAF)
        d.ellipse((x-2,y-2,x+2,y+2),fill=ROSE,outline=WINE)
        d.point((x,y-1),fill=ROSE_LIGHT)
    d.rectangle((13,23,19,25),fill=PAPER)
    d.line((14,24,18,24),fill='#736363')


def mirror(art, d, side):
    w,h = art.size
    if side:
        d.polygon(((4,3),(8,1),(11,5),(11,h-6),(8,h-3),(4,h-5)),fill='#543839',outline=INK)
        d.line((9,5,9,h-7), fill=GOLD)
        d.line((11,8,11,h-9),fill=GLASS_LIGHT)
        return
    d.ellipse((3,1,w-4,h-2),fill=WALNUT,outline=INK)
    d.ellipse((5,2,w-6,h-3),fill=GOLD_DARK,outline=GOLD)
    d.ellipse((7,4,w-8,h-5),fill=GLASS,outline='#4b4d60')
    d.line((9,16,18,7),fill=GLASS_LIGHT)
    d.line((10,19,20,9),fill='#779ba0')
    d.line((10,23,14,25),fill=BLUE)
    d.ellipse((13,1,18,4), fill=GOLD, outline=GOLD_DARK)


def shelf(art, d, side):
    w, h = art.size
    if side:
        d.polygon(((4,5),(12,5),(12,h-5),(9,h-3),(4,h-3)), fill=WOOD, outline=INK)
        d.line((11,6,11,h-6), fill=EDGE)
        for y, color in ((8,MOSS),(13,INDIGO),(18,WINE),(23,WOOD),(30,INDIGO),(35,ROSE)):
            d.rectangle((4,y,9,y+3), fill=color, outline=SHADOW)
            d.point((7,y+1), fill=GOLD_DARK)
        for y in (8, h-9):
            d.line((3,y,4,y), fill=GOLD_DARK)
        return
    d.rectangle((1,10,w-2,13),fill=WALNUT,outline=INK)
    d.line((2,10,w-3,10),fill=EDGE)
    for x,height,color in ((8,7,MOSS),(13,8,INDIGO),(17,6,WINE),(21,8,WOOD),(29,6,INDIGO),(33,5,ROSE)):
        d.rectangle((x,10-height,x+3,9),fill=color,outline=SHADOW)
        d.point((x+1,7),fill=GOLD_DARK)
    for x in (4,w-5):
        d.line((x,12,x,14),fill=GOLD_DARK)


def notes(art, d, side):
    papers = ((6,4,11,10),(6,12,12,19),(5,21,10,27)) if side else ((3,2,11,10),(11,4,21,13),(22,3,27,10))
    for x,y,r,b in papers:
        d.rectangle((x+1,y+1,r+1,b+1),fill=SHADOW)
        d.polygon(((x,y),(r,y+1),(r-1,b),(x,b-1)),fill=PAPER,outline=GOLD_DARK)
        d.line((x+2,y+4,r-2,y+4),fill='#87766e')
        d.point((x+2,y+1),fill=ROSE)


def draw_wall(front, side, artist, facing):
    shape = side if facing == 'side' else front
    art, d = image(tuple(n*TILE for n in shape))
    artist(art, d, facing == 'side')
    return art


def draw_furniture_cells(dimensions, artist, facing):
    width, depth, rise = dimensions
    spec = Furniture('', width, depth, rise)
    side = facing == 'side'
    width_cells, depth_cells = spec.floor(side)
    art, draw = image((width_cells*TILE, depth_cells*TILE+rise))
    artist(FurnitureView(draw, spec, side))
    return art
