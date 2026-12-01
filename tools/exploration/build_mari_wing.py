#!/usr/bin/env python3
"""Regenerate the mansion map and furniture from the checked-in source layout."""

import json
from pathlib import Path
from PIL import Image

from repair_art import lantern_frame, window_frame
from mari_wing_art import (
    FURNITURE, TILE, closet_debris, closet_stack, closet_web, draw_furniture, image, line,
)

ROOT = Path(__file__).resolve().parents[2] / "assets" / "exploration"
OUTPUT = ROOT / "mari_wing"
ROOMS = ROOT / "rooms"
GID = 8256
NEAREST = Image.Resampling.NEAREST


def properties(obj):
    return {entry["name"]: entry["value"] for entry in obj.get("properties", ())}


def write_json(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n")


def save_art(name, frames, colors):
    frames = list(frames)
    w, h = frames[0].size
    sheet, _ = image((w * len(frames), h))
    for i, frame in enumerate(frames):
        assert frame.size == (w, h), name
        sheet.paste(frame, (i * w, 0))
    binary_alpha = sheet.getchannel("A").point(lambda a: 255 if a >= 110 else 0)
    sheet.putalpha(binary_alpha)
    colors.update(pixel[:3] for _, pixel in sheet.getcolors(sheet.width * sheet.height) if pixel[3])
    sheet.save(OUTPUT / f"{name}.png", optimize=True)
    return w, h


def stone_tile(kind, variation):
    art, d = image((TILE, TILE))
    if kind == "plank":
        for row in range(4):
            y = row*4
            d.rectangle((0,y,15,y+3), fill=("#4f575e","#454e56","#51585e","#404952")[(row+variation)%4])
            d.line((0,y+3,15,y+3),fill="#30383e")
            x = (7 + row*8 + variation*4)%18
            d.line((x,y,x,y+2),fill="#394149")
            if x+2<15:
                d.point((x+2,y+2),fill="#6a6d68")
    elif kind == "tile":
        d.rectangle((0,0,15,15),fill="#353739")
        d.rectangle((1,1,14,14),fill=("#686663","#606764","#6d6862","#5c625f")[variation])
        d.line((2,1,13,1),fill="#868079")
        d.line((2,14,13,14),fill="#454b4d")
        for x,y in ((3,8),(9,7),(6,11),(12,4)):
            d.point(((x+variation*3)%11+2,y),fill="#74726a")
    elif kind == "wall":
        d.rectangle((0,0,15,15),fill="#3e4b54")
        d.rectangle((0,3,15,10),fill="#4f5b62")
        d.line((0,2,15,2),fill="#657076")
        d.line((0,12,15,12),fill="#324149")
        d.line((0,14,15,14),fill="#635b57")
        d.point((4+variation,7),fill="#606b6e")
        d.point((10+variation,10),fill="#445359")
    else:
        d.rectangle((0,0,15,15),fill="#394650")
        x = 4 if variation%2 else 11
        d.rectangle((x,0,x+1,15),fill="#697178")
        d.line((x-1,0,x-1,15),fill="#2c3843")
    return art


def hole(frame):
    art, d = image((22,20))
    cut = [(1,6),(6,5),(7,3),(15,4),(20,6),(19,13),(15,16),(7,17),(5,14),(1,12)]
    d.polygon(cut,fill="#30292c")
    if frame < 5:
        d.polygon([(3,7),(7,6),(9,5),(15,5),(18,7),(16,13),(13,15),(6,14)],fill="#151b22")
        line(d,[(7,6),(8,14)],"#554844",2)
        line(d,[(15,6),(14,14)],"#514641",2)
    for i,y in enumerate((5,8,11,14)):
        if frame>=5+i*2:
            d.line((4+(i%2),y,18-(i%3),y),fill=("#7a685b","#6a6259","#807167","#6e6459")[i],width=3)
            d.line((5,y-1,15,y-1),fill="#978271")
    line(d,[(1,6),(6,5),(7,3),(15,4)],"#9a8474")
    if frame < 12:
        for i in range(4):
            x = 2+((i*7+frame*3)%18)
            d.point((x,2+((i+frame)%4)),fill="#897765")
    return art


def spill(frame):
    art, d = image((48,36))
    if frame >= 9:
        return art
    points = [(2,11),(7,7),(13,7),(17,3),(26,4),(31,8),(37,10),(42,15),(40,22),
              (45,26),(41,31),(30,31),(25,33),(18,30),(10,32),(5,28),(6,23),(2,19)]
    if frame > 1:
        points = [(round(22+(x-22)*(1-frame*.072)),round(17+(y-17)*(1-frame*.07))) for x,y in points]
    d.polygon(points,fill="#344c54",outline="#50666a")
    if frame < 7:
        d.arc((10,6,26,13),175,359,fill="#819290")
        line(d,[(6,20),(11,24),(15,24)],"#7b8d8a")
        line(d,[(24,25),(30,27),(36,24)],"#687e7e")
    return art


def broken_ceramic(frame):
    art, d = image((16,16))
    if frame < 7:
        d.polygon([(2,5),(5,3),(8,4),(13,3),(14,8),(12,11),(13,13),(7,14),(3,12),(1,8)],
                  fill="#3c423f",outline="#807568")
        line(d,[(3,6),(7,9),(9,7),(10,11),(12,13)],"#25262a",2)
        d.point((6,12),fill="#aca28e")
    else:
        d.rectangle((1,1,14,14),fill="#717c74",outline="#a39f8d")
        line(d,[(2,13),(13,13)],"#57625d")
    return art


def scraps(frame):
    art, d = image((78,48))
    if frame < 5:
        pieces = ((2,9,3),(9,14,4),(20,18,3),(33,29,5),(40,27,3),(51,31,5),
                  (57,35,3),(71,38,3),(66,41,4),(19,28,2),(22,34,2),(9,38,4))
        for x,y,w in pieces:
            d.polygon([(x,y),(x+w,y+1),(x+1,y+w-1)],fill="#a99987")
            d.line((x+1,y+1,x+w,y+1),fill="#c9b8a2")
        d.arc((35,16,50,24),5,240,fill="#b0a392",width=2)
    return art


def backsplash(frame):
    art,d = image((112,20))
    for x in range(0,112,8):
        d.rectangle((x,1,x+6,10),fill=("#6b645b","#5e635d","#69675d")[(x//8)%3])
        d.line((x,1,x+6,1),fill="#817a6a")
        d.line((x,10,x+6,10),fill="#3d4341")
    if frame < 7:
        points = [(1,9),(7,6),(13,7),(16,4),(21,3),(25,4),(27,1),(32,4),(37,4),(40,7),
                  (47,8),(48,11),(44,13),(33,14),(24,17),(14,16),(8,13),(2,13)]
        d.polygon(points,fill="#444b46")
        line(d,points[:13],"#a08d77")
        for x,y in ((6,10),(12,8),(21,12),(26,9),(32,7),(40,9)):
            d.line((x,y,x+5,y),fill="#666055")
    else:
        d.polygon([(2,9),(13,6),(19,4),(26,5),(36,6),(44,9),(39,12),(14,12)],fill="#7d776b")
        line(d,[(3,9),(17,5),(28,5),(37,7)],"#a29985")
    d.rounded_rectangle((53,3,72,8),radius=2,fill="#464247",outline="#65574e")
    d.line((55,7,70,7),fill="#d0af81" if frame>=9 else "#494445")
    return art


def doorway():
    art,d = image((32,16))
    d.line((1,2,1,14),fill="#8d7766",width=2)
    d.line((30,2,30,14),fill="#8d7766",width=2)
    d.line((3,13,28,13),fill="#74665c")
    d.line((3,14,28,14),fill="#473d38")
    return art


def window_wall():
    art, d = image((48,28))
    d.rectangle((0,0,47,27),fill="#3e4b54",outline="#2d3843")
    d.line((1,1,46,1),fill="#657076")
    for y, start in ((7,4),(14,12),(21,4)):
        d.line((1,y,46,y),fill="#323e47")
        for x in range(start,47,16):
            d.line((x,y-5,x,y-1),fill="#34434c")
    d.rectangle((1,25,46,27),fill="#514e52")
    return art


def side_window(i):
    art,d = image((13,29))
    d.rectangle((2,2,11,25),fill="#474346",outline="#946e56")
    d.rectangle((4,4,9,23),fill="#5d7789" if i>=10 else "#2b3038")
    d.line((4,13,9,13),fill="#93999a")
    if i<10:
        for y in (5,11,17,22):
            d.line((3,y+1,10,y),fill="#927259",width=2)
    elif i<35:
        d.polygon([(4,4),(8,4),(9,max(8,23-i//2)),(4,max(9,24-i//2))],fill="#83716d")
    d.line((1,25,11,25),fill="#ad8c73")
    return art


def side_lantern(i):
    art,d = image((9,17))
    d.arc((2,2,7,7),180,360,fill="#a08968")
    d.rectangle((2,6,7,13),fill="#e1ae6d" if i>=8 else "#514d47",outline="#9a7e5d")
    d.line((3,7,3,12),fill="#d0ac83" if i>=8 else "#6c6053")
    d.line((1,14,8,14),fill="#776251",width=2)
    return art


def stains():
    art,d = image((34,13))
    d.polygon([(0,3),(8,1),(16,2),(20,4),(26,4),(31,7),(33,9),(23,11),(17,8),(7,9),(2,8)],
              fill="#545459")
    d.line([(0,3),(8,1),(16,2),(20,4),(26,4)],fill="#726c68")
    for x,y in ((3,7),(10,5),(12,6),(20,5),(25,8),(27,6)):
        d.point((x,y),fill="#998d7d")
    return art


def build():
    OUTPUT.mkdir(exist_ok=True)
    colors = set()
    catalog = {}
    for key, spec in FURNITURE.items():
        catalog[key] = {"name": spec.name, "frames": spec.frames, "views": {}}
        for facing, side in (("front", False), ("side", True)):
            path = f"{key}_{facing}"
            w,h = save_art(path,(draw_furniture(key,side,i) for i in range(spec.frames)),colors)
            catalog[key]["views"][facing] = dict(sprite=f"mari_wing/{path}.png",
                                                  size=[w,h],footprint=spec.floor(side))
    clips = {}
    for name, count, make in (
        ("cracked_floor",14,hole),("wet_floor",10,spill),("tile_patch",10,broken_ceramic),
        ("shards",10,scraps),("backsplash",10,backsplash),
        ("window_front",40,lambda i: window_frame(i).resize((36,27),NEAREST)),
        ("window_side",40,side_window),
        ("lantern_front",14,lambda i: lantern_frame(i).resize((12,17),NEAREST)),
        ("lantern_side",14,side_lantern),
    ):
        clips[name] = save_art(name,(make(i) for i in range(count)),colors)

    clips["door_frame"] = save_art("door_frame",[doorway()],colors)
    clips["damp_plaster"] = save_art("damp_plaster",[stains()],colors)
    for name, art in (
        ("window_wall",window_wall()),
        ("boxes_stacked",closet_stack(tall=True)),
        ("boxes_open",closet_stack(tall=False)),
        ("closet_debris",closet_debris()),
        ("web_corner",closet_web((29,21))),
        ("web_small",closet_web((20,16)).transpose(Image.Transpose.FLIP_LEFT_RIGHT)),
    ):
        clips[name] = save_art(name,[art],colors)
    for key, count in (("basin",8),("chair",10)):
        spec=FURNITURE[key]
        for facing, side in (("front",False),("side",True)):
            view = draw_furniture(key,side,4 if key=="basin" else 0)
            empty, _ = image(view.size)
            save_art(f"{key}_stored_{facing}",[empty]*(count-1)+[view],colors)

    terrain, _ = image((8*TILE,2*TILE))
    for index,(kind,var) in enumerate((kind,var) for kind in ("plank","tile","wall","side") for var in range(4)):
        terrain.paste(stone_tile(kind,var),(index%8*TILE,index//8*TILE))
    save_art("terrain",[terrain],colors)
    write_json(OUTPUT/"terrain.tsj",dict(type="tileset",name="mari_wing",tilewidth=TILE,tileheight=TILE,
               image="terrain.png",imagewidth=terrain.width,imageheight=terrain.height,columns=8,tilecount=16))
    write_json(OUTPUT/"furniture.json",catalog)

    room=json.loads((Path(__file__).with_name("sources") / "mari-wing-base.json").read_text())
    width=room["width"]
    layers={layer["name"]:layer for layer in room["layers"]}
    room["tilesets"].append(dict(firstgid=GID,source="../mari_wing/terrain.tsj"))

    def tile(layer,x,y,gid):
        layers[layer]["data"][y*width+x]=gid

    def add(layer,name,x,y,w=0,h=0,kind="",**values):
        types={int:"int",float:"float",bool:"bool",str:"string"}
        item=dict(id=room["nextobjectid"],name=name,x=x,y=y,width=w,height=h,type=kind,
                  visible=True,rotation=0,properties=[dict(name=k,type=types[type(v)],value=v)
                                                       for k,v in values.items()])
        room["nextobjectid"]+=1
        layers[layer]["objects"].append(item)
        return item

    def find(layer,name):
        return next(o for o in layers[layer]["objects"] if o["name"]==name)

    def feet(name,x,y):
        actor=find("entities",name)
        actor["x"]=x-actor["width"]/2
        actor["y"]=y-actor["height"]-properties(actor).get("foot_offset",0)

    def world_sprite(name,x,y,art,depth=0,repair="",**extra):
        values=dict(sprite=f"mari_wing/{art}.png",depth_offset=depth,**extra)
        if repair:
            values["repair_prop"]=repair
        return add("props_depth",name,x,y,*clips[art],kind="sprite",**values)

    def place(key,x,y,facing="front",name=None,collide=True,stored=False):
        spec = FURNITURE[key]
        variant = catalog[key]["views"][facing]
        side = facing=="side"
        sw,sh = variant["size"]
        fw,fd = spec.floor(side)
        assert sw >= fw*TILE and sh >= fd*TILE
        assert all(layers["floor"]["data"][row*width+col]
                   for row in range(y,y+fd) for col in range(x,x+fw)), name or key
        state = ("kitchen_leak" if key=="basin" else "kitchen_floor") if stored else spec.state
        path = f"mari_wing/{key}_stored_{facing}.png" if stored else variant["sprite"]
        name = name or spec.name
        metadata = dict(furniture_id=key, facing=facing, footprint_width=fw,footprint_depth=fd,
                        footprint_x=x*TILE,footprint_y=y*TILE)
        if state:
            metadata["repair_prop"]=state
        # A tall headboard and carved posts may extend beyond the floor footprint.
        sprite_x = x*TILE - (sw - fw*TILE)//2
        sprite_y = (y+fd)*TILE - sh
        add("props_depth",name,sprite_x,sprite_y,sw,sh,kind="sprite",sprite=path,**metadata)
        if collide:
            conditional = bool(state) and (stored or spec.state=="kitchen_pile" or key in ("basin","fallen_chair"))
            values = dict(repair_prop=state,after_repair=stored) if conditional else {}
            add("collision",name+" основание",x*TILE,y*TILE,fw*TILE,fd*TILE,**values)

    # Keep Hoshi's west kitchen and darkroom from the neighbouring layout.
    # Replace the closet fit-out and Mari's east dining area with variant A art.
    west_new = {("hoshi_"+name) for name in (
        "floor_art","bed_art","lantern_art","curtain_damage","peeling_plaster","moonlight","lantern_light"
    )}
    west_new |= {"Стена чулана","Тумбочка Хоши","Кровать Хоши","Прикроватный свет","Тапочки у кровати",
                 "Кардиган на ручке шкафа","hoshi_floor_barrier"}
    for layer in ("props_depth","lights","entities","collision"):
        objects=layers[layer]["objects"]
        objects[:]=[o for o in objects if o["name"] not in west_new
                    and not o["name"].startswith("hoshi_repair_")
                    and (o["x"]<512 or o["name"] in ("npc_mari","mari_cards","latch"))]

    for y in range(3,12):
        for x in range(8):
            floor = (1<=x<=5 and 7<=y<=10) or (y==11 and x in (3,4))
            wall = (y==6 and x<=6) or (7<=y<=10 and x in (0,6)) or (y==11 and not floor)
            for layer in ("carpets","props_back","props_front","overhead"):
                tile(layer,x,y,0)
            tile("floor",x,y,GID+(x+3*y)%4 if floor else 0)
            gid = GID+8+(x%4) if y in (6,11) else GID+12+(x%4)
            tile("walls",x,y,gid if wall else 0)

    # Rebuild collision runs from the finished floor instead of retaining the old
    # void rectangles across the relocated opening.
    collisions=layers["collision"]["objects"]
    collisions[:]=[o for o in collisions if o["name"]!="Стена или пустота"]
    floor=layers["floor"]["data"]
    for y in range(room["height"]):
        start=None
        for x in range(width+1):
            if x<width and not floor[y*width+x]:
                if start is None:
                    start=x
            elif start is not None:
                add("collision","Стена или пустота",start*TILE,y*TILE,(x-start)*TILE,TILE)
                start=None

    east=32
    for x in range(east+2,east+9):
        for y in range(12,15):
            tile("floor",x,y,GID+4+(x+y)%4)

    # The card table and bedside area each sit on their own small rug.
    for y in range(11,23):
        for x in range(east,47):
            tile("carpets",x,y,0)
    for left,right,top,bottom in ((east+5,east+9,16,20),(east+11,east+14,15,18)):
        for y in range(top,bottom+1):
            for x in range(left,right+1):
                edge=0 if x==left else 2 if x==right else 1
                band=(2072,2073,2074) if y==top else (2088,2089,2090) if y==bottom else (2080,2075+(x+y)%3,2082)
                tile("carpets",x,y,band[edge])

    for key,x,y,facing in (
        ("pantry",0,13,"side"),("sink",2,11,"front"),("counter",4,11,"front"),
        ("stove",7,11,"front"),("fuel",9,11,"side"),("buffet",10,12,"front"),
        ("card_table",6,17,"front"),("chair",8,19,"side"),("fallen_chair",3,16,"front"),
        ("dresser",11,19,"front"),("drawer",13,20,"side"),("armchair",11,21,"side"),
        ("loose_top",13,21,"side"),("basin",2,12,"front"),
        ("mari_bed",12,16,"front"),("screen",11,18,"front"),
    ):
        place(key,x+east,y,facing)
    place("chair",east+2,15,"front",name="Запасной стул у стены",stored=True)
    place("basin",east,17,"side",name="Убранный таз",stored=True)
    for key,x,y,facing in (
        ("bed",2,7,"front"),("photo_desk",4,7,"front"),("photo_box",5,9,"side"),
    ):
        place(key,x,y,facing)

    origin=east*TILE
    world_sprite("Рама прохода в чулан",48,176,"door_frame",depth=-500)
    world_sprite("Фартук и рабочая лампа",origin+32,153,"backsplash",depth=-490,repair="kitchen_floor")
    world_sprite("Лужа у мойки",origin+29,195,"wet_floor",depth=-600,repair="kitchen_floor")
    world_sprite("Битая плитка",origin+48,208,"tile_patch",depth=-590,repair="kitchen_floor")
    world_sprite("Осколки посуды",origin+37,202,"shards",depth=-580,repair="kitchen_floor")
    world_sprite("Провал в полу у кровати Мари",701,237,"cracked_floor",depth=-500,repair="floor")
    world_sprite("Кладка вокруг окна Мари",704,148,"window_wall",depth=-470)
    world_sprite("Окно Мари",708,149,"window_front",depth=-440,repair="window")
    world_sprite("Облезлая штукатурка",60,95,"damp_plaster",depth=-450)
    world_sprite("Обломки досок, верёвка и старые бумаги",17,122,"closet_debris",depth=-500)
    for name, x, y, art in (
        ("Стопка коробок у стены",16,112,"boxes_stacked"),
        ("Открытые коробки",16,144,"boxes_open"),
        ("Коробки у порога",31,160,"boxes_open"),
        ("Стопка коробок в углу",78,160,"boxes_stacked"),
    ):
        w, h = clips[art]
        world_sprite(name,x,y+TILE-h,art)
        add("collision",name,x,y,min(w,TILE),TILE)
    world_sprite("Паутина над кроватью",8,96,"web_corner",depth=-400)
    world_sprite("Паутина над снимками",76,96,"web_small",depth=-390)
    world_sprite("Паутина между коробками",72,141,"web_small",depth=13)
    world_sprite("Фонарь на столе",81,95,"lantern_front",depth=32,repair="lantern")

    # Put interaction rectangles on the near faces, on walkable tiles instead of walls.
    add("entities","mari_repair_leak",origin+35,185,23,7,kind="repair",repair_prop="kitchen_leak",interaction_distance=20)
    add("entities","mari_repair_tile",origin+48,209,15,14,kind="repair",repair_prop="kitchen_floor",interaction_distance=20)
    add("entities","mari_repair_pile",origin+176,311,9,23,kind="repair",repair_prop="kitchen_pile",interaction_distance=22)
    add("entities","mari_repair_floor",704,240,15,14,kind="repair",repair_prop="floor",interaction_distance=16)
    add("entities","mari_repair_window",720,176,14,6,kind="repair",repair_prop="window",interaction_distance=19)
    add("entities","mari_repair_bed",704,264,8,19,kind="repair",repair_prop="mari_bed",interaction_distance=17)
    add("entities","hoshi_repair_bed",42,132,7,11,kind="repair",repair_prop="bed",interaction_distance=17)
    add("entities","hoshi_repair_lantern",79,124,10,5,kind="repair",repair_prop="lantern",interaction_distance=16)
    add("collision","Провал в полу у кровати Мари",704,240,16,16,repair_prop="floor")
    add("collision","Разбитый кафель",origin+48,208,16,16,repair_prop="kitchen_floor")
    feet("npc_mari",668,270)
    find("entities","mari_cards").update(x=635,y=283)
    add("lights","Свет над картами",625,274,kind="light",color="#dc9b7a",radius=44.,intensity=1.5)
    add("lights","Свет над столешницей",origin+89,198,kind="light",color="#efc68b",radius=26.,intensity=1.9,
        repair_prop="kitchen_floor")
    add("lights","Сырой кафель",origin+49,210,kind="light",color="#88baba",radius=28.,intensity=.65)
    add("lights","Свет у кровати Мари",725,268,kind="light",color="#c5a6ad",radius=34.,intensity=1.05)
    add("lights","Фонарь Хоши",78,124,kind="light",color="#ffc88e",radius=28.,intensity=1.8,
        repair_prop="lantern")
    add("lights","Лунный свет в комнате Мари",728,190,kind="light",color="#99c1e6",radius=38.,intensity=1.25,
        repair_prop="window",window_beam=True)
    add("lights","Рассеянный свет в чулане",51,135,kind="light",color="#89aabd",radius=31.,intensity=.62)
    add("spawns","mari_wing_entrance",522,316)
    find("spawns","mari").update(x=568,y=284)
    find("spawns","hoshi_entrance").update(x=73,y=197)
    find("spawns","hoshi").update(x=73,y=159)
    write_json(ROOMS/"mansion_mari_320.tmj",room)
    palette=["GIMP Palette","Name: Mari wing","Columns: 8"]
    palette.extend("{:3} {:3} {:3}".format(*rgb) for rgb in sorted(colors))
    (ROOT/"palettes"/"mari_wing.gpl").write_text("\n".join(palette)+"\n")


if __name__=="__main__":
    build()
