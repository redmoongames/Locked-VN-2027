"""Draw the native-pixel furniture for the kitchen and closet, in both facings."""

from dataclasses import dataclass
from functools import cache
from pathlib import Path
from random import Random

from PIL import Image, ImageColor, ImageDraw

from repair_art import BED_SIZE, EXPLORATION, bed_cover, bed_mattress

TILE = 16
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
    "counter": Furniture("Столешница", 3, 1, 19),
    "stove": Furniture("Плита", 2, 1, 20, "kitchen_floor", 10),
    "pantry": Furniture("Полка для припасов", 2, 1, 36),
    "fuel": Furniture("Ящик с дровами", 1, 1, 5),
    "buffet": Furniture("Застеклённый буфет", 3, 2, 28),
    "card_table": Furniture("Карточный стол", 3, 2, 12),
    "chair": Furniture("Стул", 1, 1, 18),
    "fallen_chair": Furniture("Опрокинутый стул", 2, 1, 3, "kitchen_floor", 10),
    "dresser": Furniture("Развалившийся комод", 2, 2, 13, "kitchen_pile", 9),
    "drawer": Furniture("Выпавший ящик", 1, 1, 5, "kitchen_pile", 9),
    "armchair": Furniture("Продавленное кресло", 2, 2, 13, "kitchen_pile", 9),
    "loose_top": Furniture("Столешница на ребре", 2, 1, 12, "kitchen_pile", 9),
    "basin": Furniture("Эмалированный таз", 1, 1, 2, "kitchen_leak", 8),
    "mari_bed": Furniture("Двуспальная кровать Мари", 3, 2, 13, "mari_bed", 29),
    "screen": Furniture("Складная ширма", 2, 1, 21),
    "bed": Furniture("Односпальная кровать Хоши", 1, 2, 13, "bed", 33),
    "photo_desk": Furniture("Стол со снимками", 2, 1, 16),
    "photo_box": Furniture("Ящик Хоши", 1, 1, 4),
}


def image(size):
    canvas = Image.new("RGBA", size)
    return canvas, ImageDraw.Draw(canvas)


def line(draw, points, color, width=1):
    draw.line(points, fill=color, width=width)


def face(draw, w, h, top, color, edge, side=False, irregular=False):
    """Project the top, tall face and narrow return in a common room perspective."""
    left, right, bottom = 2, w - 3, h - 4
    top_right, lip = (right - 3, top + 8) if side else (right - 1, top + 8)
    profile = [(left, top+3), (left+3, top), (top_right-1, top), (right, top+4),
               (right, bottom-3 if irregular else bottom), (left, bottom)]
    draw.polygon(profile, fill=DARK)
    draw.polygon([(left+1, lip), (right-1, lip), (right-1, bottom-2), (left+1, bottom-1)], fill=color)
    draw.polygon([(left+1, top+4), (left+4, top+1), (top_right-1, top+1),
                  (right-1, top+5), (right-1, lip-1), (left+1, lip-1)], fill=edge)
    line(draw, [(left+2, lip+1), (right-2, lip+1)], DARK)
    line(draw, [(left+2, top+5), (left+4, top+2), (top_right-2, top+2)], IVORY if color == TEAL else LITE)
    if side:
        draw.polygon([(right-5, top+3), (right-1, top+5), (right-1, bottom-2), (right-5, bottom-5)], fill=DARK)
        for y in range(lip+5, bottom-4, 5):
            line(draw, [(left+3, y), (right-7, y)], edge)
    else:
        draw.rectangle((left+1, bottom, left+4, bottom+2), fill=DARK)
        draw.rectangle((right-4, bottom, right-1, bottom+2), fill=DARK)
    return left+2, lip+3, right-2, bottom-3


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


def basin(draw, x, y, w, h, full=True):
    draw.ellipse((x,y,x+w-1,y+h-1), fill="#292a31")
    draw.ellipse((x+1,y+1,x+w-2,y+h-2), fill=IVORY)
    draw.ellipse((x+2,y+2,x+w-3,y+h-3), fill=TEAL if full else "#574e4d")
    line(draw, [(x+3,y+h-3),(x+w-4,y+h-3)], METAL)


def chair(draw, w, h, side):
    if side:
        line(draw, [(3,h-6),(3,6),(8,4),(8,h-12)], DARK, 3)
        line(draw, [(4,7),(7,6),(7,h-14)], EDGE, 2)
        draw.polygon([(5,h-18),(10,h-20),(13,h-16),(11,h-11),(5,h-12)], fill=WOOD, outline=DARK)
        line(draw, [(6,h-15),(11,h-15),(11,h-5)], LITE, 2)
    else:
        draw.rounded_rectangle((3,4,w-4,h-16), radius=3, fill=WOOD, outline=DARK)
        draw.rectangle((5,7,w-6,h-20), fill="#936653", outline=DARK)
        draw.polygon([(4,h-16),(w-5,h-16),(w-3,h-11),(w-5,h-8),(3,h-8),(2,h-12)],
                     fill=LITE, outline=DARK)
        line(draw, [(4,h-8),(4,h-3)], EDGE,2)
        line(draw, [(w-5,h-8),(w-5,h-3)], WOOD,2)


@cache
def mansion_bed_frames():
    w, h = BED_SIZE
    with Image.open(Path(__file__).with_name("sources") / "hoshi-bed.png") as sheet:
        return tuple(sheet.crop((x,0,x+w,h)) for x in range(0,sheet.width,w))


def dyed(art, palette):
    colors = {ImageColor.getrgb(old):ImageColor.getrgb(new) for old,new in palette.items()}
    result = art.copy()
    result.putdata([(*colors.get((r,g,b),(r,g,b)),a) for r,g,b,a in art.getdata()])
    return result


RED_COVER = {
    "#435c60":"#8d3942", "#32474c":"#572d38", "#788b86":"#c26b67", "#526e70":"#aa4b52",
    "#6c454d":"#74303b", "#9c6770":"#b95f60", "#9b7468":"#b87969", "#ad9276":"#c19476",
}
BLUE_COVER = {
    "#435c60":"#375984", "#32474c":"#293a58", "#788b86":"#8eacc3", "#526e70":"#5478a1",
    "#6c454d":"#445b80", "#9c6770":"#738baa", "#9b7468":"#7896b3", "#ad9276":"#9bafbf",
}
NEAREST = Image.Resampling.NEAREST


def hoshi_bed_front(frame):
    source = mansion_bed_frames()[frame].crop((6,13,46,63))
    if frame >= 21:
        cover = source.crop((10,19,34,44))
        source.paste(dyed(cover,RED_COVER),(10,19))
    return source.resize((28,50),NEAREST)


def wide_woodwork(piece):
    """Keep the original posts at native width and extend the panel between them."""
    w,h = piece.size
    result, _ = image((46,h))
    result.paste(piece.crop((0,0,5,h)),(0,0))
    result.paste(piece.crop((5,0,w-5,h)).resize((36,h),NEAREST),(5,0))
    result.paste(piece.crop((w-5,0,w,h)),(41,0))
    return result


@cache
def mansion_pillow():
    with Image.open(EXPLORATION / "mansion_props" / "sprites.png") as atlas:
        # The pillow in the same front-facing bed used by the original repair sheet.
        return atlas.crop((76,286,95,296))


def mari_bed_front(frame):
    art, draw = image((48,50))
    originals = mansion_bed_frames()
    skeleton = originals[15].crop((12,13,43,62))
    head = originals[0 if frame < 4 else 15].crop((12,13,43,25))
    art.alpha_composite(wide_woodwork(head),(1,0))
    draw.polygon([(5,13),(42,13),(44,43),(5,44)],fill=(12,15,16,147))
    slat_height = min(27,max(0,frame-2)*5)
    if slat_height:
        slats = skeleton.crop((5,16,26,16+slat_height)).resize((36,slat_height),NEAREST)
        art.alpha_composite(slats,(6,16))
    # The rails spread to fit the wide headboard before the mattress drops in.
    gap = max(0,5-frame)
    for left,right,x in ((0,5,1+gap),(26,31,42-gap)):
        art.alpha_composite(skeleton.crop((left,12,right,43)),(x,12))
    if frame >= 9:
        lift = max(0,12-3*(frame-9))
        art.alpha_composite(bed_mattress().resize((38,30),NEAREST),(5,14-lift))
    if frame >= 19:
        width = min(38,8+(frame-19)*6)
        quilt = dyed(bed_cover(),BLUE_COVER).resize((width,25),NEAREST)
        art.alpha_composite(quilt,((48-width)//2,19))
    pillow = mansion_pillow().resize((17,10),NEAREST)
    for x,first in ((6,14),(25,17)):
        if frame >= first:
            lift = max(0,8-3*(frame-first))
            art.alpha_composite(pillow,(x,13-lift))
    footboard = wide_woodwork(skeleton.crop((0,38,31,49)))
    art.alpha_composite(footboard,(1,38+max(0,5-frame)//2))
    return art


class BedSurface:
    """Place deck features in bed coordinates, with vertical lift in screen pixels."""

    def __init__(self, draw, width, side):
        self.draw = draw
        self.right = width - 3
        self.side = side

    def points(self, points, lift=0):
        return [(y, x+10-lift) if self.side else (x, y+10-lift) for x,y in points]

    def panel(self, left, top, right, bottom, fill, outline=None, lift=0):
        corners = [(left+1,top),(right-1,top),(right,top+1),
                   (right,bottom),(left,bottom),(left,top+1)]
        self.draw.polygon(self.points(corners,lift),fill=fill,outline=outline)

    def stripe(self, points, color, width=1, lift=0):
        line(self.draw,self.points(points,lift),color,width)

    def headboard(self, split=False):
        right = self.right
        left, edge = self.points([(2,4),(right,4)])
        if self.side:
            vertices = [left,edge,(edge[0]+3,edge[1]-2),
                        (edge[0],edge[1]-9),(left[0]-2,left[1]-9)]
        else:
            vertices = [left,edge,(edge[0]-2,edge[1]-10),(left[0]+2,left[1]-10)]
        self.draw.polygon(vertices,fill=WOOD,outline=DARK)
        self.stripe([(3,4),(right-1,4)],EDGE,lift=7)
        if split:
            self.draw.point(self.points([(right//2,4)],lift=5)[0],fill=DARK)

    def slats(self, count):
        for y in range(7,7+count*4,4):
            self.stripe([(4,y),(self.right-2,y)],LITE,2)
            self.stripe([(5,y),(self.right-3,y)],EDGE)

    def footboard(self, center_detail=False):
        right = self.right
        self.stripe([(2,28),(right,28)],DARK,4)
        self.stripe([(2,27),(right,27)],EDGE)
        if center_detail:
            self.stripe([(right//2-4,28),(right//2+5,28)],LITE,2)


def hoshi_bed(draw, w, h, side, frame):
    surface = BedSurface(draw, h-13 if side else w, side)
    right = surface.right
    surface.headboard()
    surface.panel(2,5,right,29,"#30252a",DARK)
    surface.stripe([(2,5),(2,28)],WOOD,2)
    if frame < 15:
        surface.slats(min(6,2+frame//2))
        bend = max(0,5-frame//3)
        surface.stripe([(right,6),(right-bend,20),(right-bend,29)],EDGE,2)
        surface.stripe([(3,28),(right-bend,30)],WOOD,2)
        return
    surface.slats(6)
    surface.stripe([(right,5),(right,28)],WOOD,2)
    if frame >= 16:
        lift = max(0,7-2*(frame-16))
        surface.panel(3,5,right-1,27,"#b6a08b",DARK,lift)
        surface.stripe([(4,26),(right-2,26)],"#7e6966",lift=lift)
    if frame >= 20:
        surface.panel(4,6,right-2,11,"#d4c3ab","#8e7870")
    if frame >= 21:
        hem = min(26,12+(frame-21)*2)
        surface.panel(3,12,right-1,hem,"#9f3c44")
        surface.stripe([(4,13),(right-2,13)],"#d56762")
        surface.stripe([(4,hem),(right-2,hem)],"#5e2938",2 if frame < 29 else 1)
        if hem >= 21:
            surface.stripe([(right-3,15),(right-3,hem-2)],"#b45055")
    surface.footboard()


def mari_bed(draw, w, h, side, frame):
    surface = BedSurface(draw, h-13 if side else w, side)
    right = surface.right
    middle = (right+2)//2
    draw.ellipse((1,12,w-2,h-1),fill="#28252b")
    surface.headboard(split=True)
    surface.panel(2,5,right,29,"#332934",DARK)
    surface.slats(min(6,1+frame//2))
    # Both side rails slide in to brace the wide frame.
    gap = max(0,4-frame//2)
    surface.stripe([(2+gap,5),(2,27)],LITE,2)
    surface.stripe([(right-gap,5),(right,27)],LITE,2)
    if frame >= 9:
        lift = max(0,12-3*(frame-9))
        surface.panel(3,5,right-1,27,"#c0b3a5","#695c63",lift)
        surface.stripe([(4,25),(right-2,25)],"#8e8385",lift=lift)
    for left,end,first in ((5,middle-2,14),(middle+2,right-3,17)):
        if frame >= first:
            lift = max(0,8-3*(frame-first))
            surface.panel(left,6,end,12,"#e1d3c3","#9a8b8b",lift)
    if frame >= 19:
        # The folded quilt opens sideways, then its lower edge settles.
        span = min(20,3+(frame-19)*3)
        left, edge = max(3,middle-span), min(right-1,middle+span)
        hem = min(27,22+(frame-19))
        surface.panel(left,13,edge,hem,"#345f91","#273e64")
        surface.stripe([(left+1,14),(edge-1,14)],"#83a9ca",2)
        for x in range(left+4,edge-2,6):
            surface.stripe([(x,16),(x,hem-2)],"#467bb1")
        surface.stripe([(left+1,hem-2),(edge-1,hem-2)],"#588eb9",2)
    if frame >= 5:
        surface.footboard(center_detail=True)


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


def closet_debris():
    art, d = image((79,47))
    for points in (
        [(1,18),(14,22),(11,24),(1,21)], [(60,9),(68,0),(71,1),(63,12)],
        [(70,32),(77,34),(75,36),(69,34)], [(21,26),(31,26),(32,30),(25,32)],
        [(55,37),(60,35),(65,39),(62,41),(55,40)], [(12,39),(30,41),(29,43),(11,42)],
    ):
        d.polygon(points,fill="#786053",outline="#493a3a")
    d.arc((25,32,44,43),25,325,fill="#8c735e")
    d.arc((31,35,48,44),10,240,fill="#66544e")
    d.polygon([(46,14),(50,13),(54,17),(50,19),(45,17)],fill="#9a8974")
    d.line((46,16,51,17),fill="#61514c")
    for x,y in ((19,20),(23,34),(6,30),(36,24),(66,20),(72,28),(48,42)):
        d.point((x,y),fill="#a08a75")
    return art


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


def draw_furniture(key, side=False, frame=0):
    spec = FURNITURE[key]
    if not side and key == "bed":
        return hoshi_bed_front(frame)
    if not side and key == "mari_bed":
        return mari_bed_front(frame)
    width, depth = spec.floor(side)
    w, h = width*TILE, depth*TILE+spec.rise
    art, d = image((w,h))
    if (spec.state == "kitchen_pile" and frame >= {"drawer":5,"loose_top":6,"armchair":7,"dresser":8}[key]
            or key == "basin" and frame >= 7 or key == "fallen_chair" and frame >= 8):
        return art

    if key in ("sink","counter","stove","pantry","buffet","dresser","photo_desk"):
        top = 5 if key != "buffet" else 3
        if side and key in ("sink","counter","stove"):
            # A deep top occupies the rotated footprint, with the working face on the right.
            floor_top = top + max(8,depth*TILE-9)
            d.polygon([(2,top+7),(6,top),(w-3,top+3),(w-2,floor_top+3),(w-6,floor_top+8),
                       (2,floor_top+4)], fill=TEAL if key!="counter" else LITE, outline=DARK)
            d.polygon([(2,floor_top+3),(w-5,floor_top+7),(w-5,h-4),(2,h-6)],
                      fill=WOOD if key!="stove" else "#535756",outline=DARK)
            line(d, [(w-5,top+6),(w-5,h-5)], EDGE)
            if key == "sink":
                basin(d,3,top+8,w-5,min(15,floor_top-top-2),False)
                line(d,[(5,top+9),(5,top+3),(8,top+1),(11,top+3)],METAL,2)
                if frame<6:
                    line(d,[(4,h-12),(4,h-8),(8,h-7)],METAL,2)
            elif key == "stove":
                for y in (top+6,top+14):
                    d.ellipse((4,y,10,y+5),fill=DARK,outline="#8a8174")
                if frame>=9:
                    d.arc((5,top,12,top+11),180,360,fill=METAL,width=2)
                    d.polygon([(3,top+11),(6,top+6),(11,top+6),(12,top+12),(5,top+13)],
                              fill=TEAL,outline=METAL)
            else:
                for y in range(top+11,floor_top,7):
                    line(d,[(4,y),(w-6,y-2)],EDGE)
                d.polygon([(4,top+12),(9,top+10),(11,top+17),(6,top+19)],fill=IVORY,outline=WOOD)
            return art
        face_color = TEAL if key=="stove" else ("#654544" if key=="buffet" else WOOD)
        boundaries = face(d,w,h,top,face_color,"#7f7970" if key=="stove" else EDGE,side,key=="dresser")
        x0,y0,x1,y1=boundaries
        if key == "sink":
            basin(d,4,8,w-8,9,False)
            line(d,[(w//2,11),(w//2,6),(w//2+2,3),(w//2+6,5),(w//2+6,8)],METAL,2)
            d.point((w//2,4),fill=IVORY)
            if frame<6:
                d.rectangle((x0,y0+2,x1,y1),fill=DARK)
                line(d,[(11,y0+2),(11,y1-4),(17,y1-2),(22,y1-4),(22,y0+2)],TEAL,3)
                line(d,[(12,y1-4),(17,y1-3),(22,y1-4)],METAL)
                if frame<3:
                    d.point((18,y1+4+frame),fill="#91adad")
                d.polygon([(4,y0+2),(8,y0),(12,y1-3),(6,y1+4),(3,y1-1)],fill=LITE,outline=DARK)
            else:
                panel(d,(x0,y0+3,x1,y1),2)
        elif key == "stove":
            for x in (7,w-12):
                d.ellipse((x,8,x+6,12),fill=DARK,outline="#b2a192")
            d.rectangle((x0+2,y0+1,x1-2,y1-2),fill="#37323b",outline="#877970")
            line(d,[(x0+5,y0+4),(x1-5,y0+4)],METAL,2)
            if frame>=9:
                d.arc((10,0,20,11),180,360,fill=METAL,width=2)
                d.polygon([(8,11),(10,5),(21,5),(24,10),(21,12),(9,12)],fill=TEAL,outline=METAL)
                d.point((16,3),fill=IVORY)
                d.line([(19,2),(22,0)],fill="#8d8a82")
        elif key in ("pantry","buffet"):
            glass = key == "buffet"
            if side:
                line(d, [(x0,y0+3),(x1-4,y0+3)], EDGE,2)
                if glass:
                    d.rectangle((x0,y0+7,x0+4,y1-11),fill="#344450")
                else:
                    d.rectangle((x0,y0+6,x0+3,y1-3),fill="#454047")
            else:
                for yy in range(y0+1,y1-14,11):
                    d.rectangle((x0,yy,x1,yy+8),fill="#303541" if glass else "#3d3035",outline=DARK)
                    for i,x in enumerate(range(x0+3,x1-2,7)):
                        if glass:
                            d.ellipse((x,yy+2,x+4,yy+6),fill=TEAL if i%2 else "#8a9184")
                            d.point((x+1,yy+3),fill=IVORY)
                        else:
                            d.rectangle((x,yy+2,x+3,yy+6),fill=("#746253",TEAL,"#755d47")[i%3])
                            line(d,[(x,yy+2),(x+3,yy+2)],LITE)
                if glass:
                    line(d,[(w//2,15),(w//2,y1-11)],LITE,2)
                    line(d,[(11,19),(15,23),(13,26),(17,31),(15,35)],METAL)
            if y1>29:
                panel(d,(x0,y1-12,x1,y1),1 if side else 2)
        elif key == "dresser":
            if side:
                line(d,[(x0,y1-10),(x1,y1-13)],DARK,3)
            else:
                for yy in range(y0+1,y1-4,8):
                    panel(d,(x0,yy,x1,yy+6),1)
                d.polygon([(4,y0+2),(w-6,y0+6),(w-9,y0+11),(3,y0+6)],fill=LITE,outline=DARK)
                line(d,[(w-8,y0+12),(w-13,y0+17),(w-13,y1)],"#bf987b")
        else:
            panel(d,(x0,y0,x1,y1),2 if key=="counter" and not side else 1)
            if key=="counter":
                d.polygon([(7,10),(20,9),(24,12),(9,14)],fill="#b68e64",outline=DARK)
                d.ellipse((w-14,9,w-8,14),fill="#78574c",outline=DARK)
                line(d,[(w-13,11),(w-9,11)],IVORY)
            if key=="photo_desk":
                if side:
                    d.rectangle((4,7,10,12),fill=DARK,outline="#6e7c7d")
                    d.point((5,8),fill=METAL)
                    d.polygon([(6,13),(10,12),(12,16),(7,17)],fill=IVORY)
                else:
                    d.rectangle((7,8,14,13),fill=DARK,outline="#6e7c7d")
                    d.point((10,10),fill=METAL)
                    d.polygon([(17,9),(24,9),(25,13),(18,13)],fill=IVORY)
                    line(d,[(19,11),(23,11)],TEAL)
    elif key == "bed":
        hoshi_bed(d,w,h,side,frame)
    elif key == "mari_bed":
        mari_bed(d,w,h,side,frame)
    elif key == "screen":
        if side:
            posts=[(4,4),(12,h//2-8),(5,h-6)]
        else:
            posts=[(3,h-6),(w//2,h-12),(w-4,h-6)]
        for (x,y),(xx,yy) in zip(posts,posts[1:]):
            d.polygon([(x,y),(x,y-18 if not side else max(3,y-17)),(xx,max(4,yy-18)),(xx,yy)],
                      fill="#635268",outline=DARK)
            line(d,[(x,y),(x,max(3,y-18)),(xx,max(4,yy-18))],EDGE,2)
            line(d,[(x+1,y-6),(xx,yy-6)],"#8a6c76")
        x,y=posts[-1]
        line(d,[(x,y),(x,max(4,y-18))],EDGE,2)
    elif key == "chair":
        chair(d,w,h,side)
    elif key == "fallen_chair":
        if side:
            line(d,[(5,2),(4,h-4),(10,h-7)],WOOD,3)
            for y in range(6,h-8,6):
                line(d,[(4,y),(10,y-2)],EDGE,2)
        else:
            d.polygon([(3,12),(7,4),(15,5),(16,10),(25,11),(29,15),(10,16)],fill=WOOD,outline=DARK)
            d.polygon([(7,6),(12,5),(16,9),(12,12),(6,10)],fill=LITE,outline=DARK)
            for i in (17,24):
                line(d,[(i,11),(i+4,7)],EDGE,2)
    elif key == "card_table":
        draw_legs = (3,w-6) if not side else (3,w-7)
        for x in draw_legs:
            d.rectangle((x,h-17,x+2,h-4),fill=DARK)
            line(d,[(x+1,h-13),(x+1,h-5)],EDGE)
        d.rounded_rectangle((2,7,w-3,h-13),radius=6,fill=WOOD,outline=DARK,width=2)
        d.rounded_rectangle((5,9,w-6,h-17),radius=5,fill="#75474b",outline=EDGE)
        for i in range(3):
            x = w-20+i*4 if not side else 8+i*3
            y = 16+i if not side else 16+i*4
            d.polygon([(x,y),(x+4,y-2),(x+7,y+3),(x+3,y+5)],fill=IVORY,outline="#988571")
            d.point((x+4,y+1),fill="#733e42")
        d.ellipse((8,15,12,19),fill="#5d4144",outline="#af9270")
    elif key == "armchair":
        top, bottom = 8, h-5
        d.rounded_rectangle((2,top,w-3,bottom),radius=5,fill="#51404d",outline=DARK,width=2)
        if side:
            d.polygon([(4,top+2),(11,top),(13,top+10),(w-5,bottom-10),(w-6,bottom-2),
                       (4,bottom-3)],fill="#735459",outline=DARK)
        else:
            d.polygon([(6,top+3),(w-8,top+5),(w-13,top+17),(9,top+15)],fill="#765653",outline="#94736a")
            d.polygon([(7,top+19),(w-8,top+17),(w-6,bottom-4),(7,bottom-7)],fill="#775e5d",outline=DARK)
            d.rounded_rectangle((2,top+16,7,bottom-3),radius=2,fill="#624954",outline=DARK)
        line(d,[(w//2-4,top+8),(w//2+1,top+12),(w//2,top+16)],"#bd9978")
        d.point((w//2+1,top+12),fill=DARK)
    elif key == "loose_top":
        vertices = ([(3,9),(w-4,2),(w-3,h-7),(3,h-2)] if not side else
                    [(4,3),(10,1),(w-3,h-10),(7,h-2)])
        d.polygon(vertices,fill=WOOD,outline=DARK)
        a,b,c,_=vertices
        line(d,[a,b,c],EDGE,2)
        line(d,[(a[0]+2,a[1]+4),(b[0]+(1 if side else -2),b[1]+7),(c[0]-2,c[1]-2)],LITE)
    elif key == "basin":
        basin(d,1,6 if not side else 4,w-2,h-8,frame<3)
    else:
        points = [(2,8),(w-4,5),(w-2,h-6),(w-4,h-3),(3,h-4)]
        d.polygon(points,fill=WOOD,outline=DARK)
        if side:
            d.polygon([(3,9),(w-4,6),(w-5,h-7),(4,h-6)],fill="#504048",outline=LITE)
            line(d,[(w-4,7),(w-4,h-5)],EDGE)
        else:
            d.polygon([(3,8),(w-5,6),(w-3,h-10),(4,h-9)],fill="#3e3036",outline=LITE)
        if key == "fuel":
            for x,y in ((4,8),(7,6),(10,9)):
                line(d,[(x,y),(x+2,y+4)],EDGE,2)
        else:
            line(d,[(4,h-8),(w-4,h-8)],EDGE)
        if key == "photo_box":
            d.polygon([(5,8),(8,7),(11,10),(7,11)],fill=IVORY)
        if key == "drawer":
            d.point((w//2,h-6),fill=IVORY)
    if spec.state == "kitchen_pile" and frame > 0:
        rng = Random(frame+sum(ord(c) for c in key))
        for _ in range(frame):
            x,y=rng.randrange(2,w-2),rng.randrange(4,h-2)
            if art.getpixel((x,y))[3]:
                d.point((x,y),fill="#9a7f6d")
    return art
