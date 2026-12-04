#!/usr/bin/env python3
"""Regenerate the mansion map and furniture from the checked-in source layout."""

import json
from pathlib import Path
from PIL import Image

from alpina_art import cabin_props
from cemetery_art import CEMETERY_FLOOR_OBJECTS, cemetery_tiles
from darkroom_art import DARKROOM_FLOOR_OBJECTS, draw_floor_object
from greenhouse_art import greenery_sprites
from greenhouse_concept_art import concept_props, concept_tileset
from kitchen_art import kitchen_sprites, kitchen_tiles
from repair_art import lantern_frame
from mari_wing_art import (
    FURNITURE, TILE, closet_stack, draw_furniture, floor_debris, image, line,
)
from mounted_art import hanging_objects, masonry_tile, mount_metadata, wall_objects
from medical_wing_art import medical_game_sprites
from operating_room_art import operating_sprites

ROOT = Path(__file__).resolve().parents[2] / "Assets" / "Mansion"
OUTPUT = ROOT / "Locations/Mari-Wing"
SPRITES = ROOT / "Props/Sprites"
ROOMS = ROOT / "Maps"
GID = 8256
NEAREST = Image.Resampling.NEAREST
STORED_FRAMES = {"basin": 8, "chair": 10}


def properties(obj):
    return {entry["name"]: entry["value"] for entry in obj.get("properties", ())}


def write_json(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n")


def save_art(path, frames, colors):
    frames = list(frames)
    w, h = frames[0].size
    sheet, _ = image((w * len(frames), h))
    for i, frame in enumerate(frames):
        assert frame.size == (w, h), path
        sheet.paste(frame, (i * w, 0))
    binary_alpha = sheet.getchannel("A").point(lambda a: 255 if a >= 110 else 0)
    sheet.putalpha(binary_alpha)
    colors.update(pixel[:3] for _, pixel in sheet.getcolors(sheet.width * sheet.height) if pixel[3])
    path.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(path, optimize=True)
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


def work_lamp(frame):
    art, d = image((2*TILE, TILE))
    d.rounded_rectangle((5, 3, 24, 8), radius=2, fill="#464247", outline="#65574e")
    d.line((7, 7, 22, 7), fill="#d0af81" if frame >= 9 else "#494445")
    return art


def doorway():
    art,d = image((32,16))
    d.line((1,2,1,14),fill="#8d7766",width=2)
    d.line((30,2,30,14),fill="#8d7766",width=2)
    d.line((3,13,28,13),fill="#74665c")
    d.line((3,14,28,14),fill="#473d38")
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


def build_terrain(folder_name, name, tiles, columns, colors):
    tiles = list(tiles)
    width = columns * TILE
    height = ((len(tiles) + columns - 1) // columns) * TILE
    atlas, _ = image((width, height))
    metadata = []
    for index, (name, art) in enumerate(tiles):
        atlas.paste(art, (index % columns * TILE, index // columns * TILE))
        metadata.append(dict(id=index, properties=[dict(name="name", type="string", value=name)]))
    folder = SPRITES / "tiles" / folder_name
    save_art(folder / "terrain.png", [atlas], colors)
    write_json(folder / "terrain.tsj", dict(type="tileset", name=name,
               tilewidth=TILE, tileheight=TILE, image="terrain.png", imagewidth=width,
               imageheight=height, columns=columns, tilecount=len(tiles), tiles=metadata))


def add_sprite_pack(catalog, packs, colors):
    for category, entries in packs.items():
        mounted = category in ("wall_objects", "hanging_objects")
        for key, (name, variants) in entries.items():
            views = {}
            for variant, (art, footprint) in variants.items():
                path = SPRITES / category / key / f"{variant}.png"
                w, h = save_art(path, [art], colors)
                views[variant] = dict(sprite=path.relative_to(ROOT).as_posix(), size=[w, h],
                                      footprint=list(footprint))
                if mounted:
                    views[variant]["frames"] = 1
            entry = dict(name=name, views=views)
            if not mounted:
                entry["frames"] = 1
            catalog[category][key] = entry


def build_kitchen_pack(catalog):
    colors = set()
    add_sprite_pack(catalog, kitchen_sprites(), colors)
    build_terrain("kitchen", "Кухня Хоши", kitchen_tiles(), 8, colors)
    palette = ["GIMP Palette", "Name: Hoshi kitchen concepts", "Columns: 8"]
    palette.extend("{:3} {:3} {:3}".format(*rgb) for rgb in sorted(colors))
    (ROOT / "Palettes" / "kitchen_concepts.gpl").write_text("\n".join(palette) + "\n")


def build():
    colors = set()
    catalog = {}
    for key, spec in FURNITURE.items():
        folder = SPRITES / "objects" / key
        views = {}
        for facing, side in (("front", False), ("side", True)):
            path = folder / f"{facing}.png"
            w, h = save_art(path, (draw_furniture(key, side, i) for i in range(spec.frames)), colors)
            columns, rows = spec.floor(side)
            if (w, h) != (columns*TILE, rows*TILE + spec.rise):
                raise ValueError(f"{path} does not match its catalog footprint")
            view = dict(sprite=path.relative_to(ROOT).as_posix(), size=[w, h], footprint=[columns, rows])
            if key in STORED_FRAMES:
                count = STORED_FRAMES[key]
                stored_path = folder / "stored" / path.name
                stored = draw_furniture(key, side, 4 if key == "basin" else 0)
                empty, _ = image(stored.size)
                save_art(stored_path, [empty] * (count - 1) + [stored], colors)
                view["stored"] = dict(sprite=stored_path.relative_to(ROOT).as_posix(), frames=count)
            views[facing] = view
        catalog[key] = dict(name=spec.name, frames=spec.frames, views=views)

    floor_catalog = {}
    floor_sprites = [
        (f"debris_{columns}x{rows}", f"Мусор на полу {columns} × {rows}", floor_debris(columns, rows))
        for columns, rows in ((1, 1), (1, 2), (2, 1), (2, 2))
    ]
    floor_sprites += [
        (key, name, draw_floor_object(draw_item, (columns * TILE, rows * TILE)))
        for key, (name, columns, rows, draw_item) in (DARKROOM_FLOOR_OBJECTS | CEMETERY_FLOOR_OBJECTS).items()
    ]
    for key, name, front in floor_sprites:
        folder = SPRITES / "floor_objects" / key
        views = {}
        for facing, art in (("front", front), ("side", front.transpose(Image.Transpose.ROTATE_270))):
            path = folder / f"{facing}.png"
            w, h = save_art(path, [art], colors)
            views[facing] = dict(sprite=path.relative_to(ROOT).as_posix(),
                                 size=[w, h], footprint=[w // TILE, h // TILE])
        floor_catalog[key] = dict(name=name, frames=1, views=views)

    mounted = {}
    for category, entries in (("wall_object", wall_objects()), ("hanging_object", hanging_objects())):
        mounted[category] = {}
        for key, (name, variants) in entries.items():
            views = {}
            for variant, frames in variants.items():
                filename = f"photo_line_{variant}" if key == "photo_line" else variant
                path = SPRITES / f"{category}s" / key / f"{filename}.png"
                w, h = save_art(path, frames, colors)
                views[variant] = dict(sprite=path.relative_to(ROOT).as_posix(), size=[w, h],
                                      footprint=[w//TILE, h//TILE], frames=len(frames))
            mounted[category][key] = dict(name=name, views=views)
    build_terrain("cemetery", "Кладбище", cemetery_tiles(TILE), 3, colors)

    sprite_catalog = {"objects": catalog, "floor_objects": floor_catalog,
                      **{f"{category}s": entries for category, entries in mounted.items()}}
    sprite_packs = operating_sprites()
    for pack in (greenery_sprites(), cabin_props(), concept_props(), medical_game_sprites()):
        for category, entries in pack.items():
            sprite_packs[category].update(entries)
    add_sprite_pack(sprite_catalog, sprite_packs, colors)
    build_kitchen_pack(sprite_catalog)
    electrical_catalog = Path(__file__).with_name("sources") / "electrical-room-catalog.json"
    for category, entries in json.loads(electrical_catalog.read_text(encoding="utf-8")).items():
        sprite_catalog[category].update(entries)
    greenhouse_tiles, greenhouse_tileset = concept_tileset()
    greenhouse_terrain = SPRITES / "tiles" / "greenhouse_concepts"
    save_art(greenhouse_terrain / "terrain.png", [greenhouse_tiles], colors)
    write_json(greenhouse_terrain / "terrain.tsj", greenhouse_tileset)

    clips = {}
    for name, count, make in (
        ("cracked_floor",14,hole),("wet_floor",10,spill),("tile_patch",10,broken_ceramic),
        ("shards",10,scraps),
        ("work_lamp",10,work_lamp),
        ("window_side",40,side_window),
        ("lantern_front",14,lambda i: lantern_frame(i).resize((12,17),NEAREST)),
        ("lantern_side",14,side_lantern),
    ):
        clips[name] = save_art(OUTPUT / f"{name}.png", (make(i) for i in range(count)), colors)

    for name, art in (
        ("door_frame", doorway()),
        ("boxes_stacked",closet_stack(tall=True)),
        ("boxes_open",closet_stack(tall=False)),
    ):
        clips[name] = save_art(OUTPUT / f"{name}.png", [art], colors)

    terrain, _ = image((8*TILE,4*TILE))
    for index,(kind,var) in enumerate((kind,var) for kind in ("plank","tile","wall","side") for var in range(4)):
        terrain.paste(stone_tile(kind,var),(index%8*TILE,index//8*TILE))
    masonry_gid = {}
    for style in ("darkroom", "mari_window"):
        for course in range(2):
            for column in range(3):
                index = 16 + len(masonry_gid)
                masonry_gid[style, course, column] = GID + index
                terrain.paste(masonry_tile(style, column, course), (index%8*TILE,index//8*TILE))
    save_art(OUTPUT / "terrain.png", [terrain], colors)
    write_json(OUTPUT/"terrain.tsj",dict(type="tileset",name="mari_wing",tilewidth=TILE,tileheight=TILE,
               image="terrain.png",imagewidth=terrain.width,imageheight=terrain.height,
               columns=8,tilecount=16 + len(masonry_gid)))
    write_json(SPRITES / "catalog.json", sprite_catalog)

    room=json.loads((Path(__file__).with_name("sources") / "mari-wing-base.json").read_text())
    width=room["width"]
    layers={layer["name"]:layer for layer in room["layers"]}
    room["tilesets"].append(dict(firstgid=GID,source="../Locations/Mari-Wing/terrain.tsj"))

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
        values=dict(sprite=f"Locations/Mari-Wing/{art}.png",depth_offset=depth,**extra)
        if repair:
            values["repair_prop"]=repair
        return add("props_depth",name,x,y,*clips[art],kind="sprite",**values)

    def wall_sprite(name, x, y, columns, rows, art, offset=0, **extra):
        assert clips[art] == (columns*TILE, rows*TILE), art
        assert all(layers["walls"]["data"][row*width+col]
                   for row in range(y, y+rows) for col in range(x, x+columns)), name
        return world_sprite(name, x*TILE, y*TILE+offset, art, mount="wall",
                            wall_x=x*TILE, wall_y=y*TILE, wall_width=columns, wall_height=rows, **extra)

    def mount(category, key, variant, x, y, repair=""):
        entry = mounted[category][key]
        view = entry["views"][variant]
        w, h = view["size"]
        details = mount_metadata(category, key, variant, w, h, x, y)
        if repair:
            details["repair_prop"] = repair
        add("props_depth", entry["name"], x, y, w, h, kind="sprite", sprite=view["sprite"], **details)

    def place(key,x,y,facing="front",name=None,collide=True,stored=False):
        spec = FURNITURE[key]
        variant = catalog[key]["views"][facing]
        side = facing=="side"
        sw,sh = variant["size"]
        fw,fd = spec.floor(side)
        assert sw == fw*TILE and sh >= fd*TILE
        assert all(layers["floor"]["data"][row*width+col]
                   for row in range(y,y+fd) for col in range(x,x+fw)), name or key
        state = ("kitchen_leak" if key=="basin" else "kitchen_floor") if stored else spec.state
        path = variant["stored"]["sprite"] if stored else variant["sprite"]
        name = name or spec.name
        metadata = dict(furniture_id=key, facing=facing, footprint_width=fw,footprint_depth=fd,
                        footprint_x=x*TILE,footprint_y=y*TILE)
        if state:
            metadata["repair_prop"]=state
        # Height is projected above the floor footprint.
        sprite_x = x*TILE
        sprite_y = (y+fd)*TILE - sh
        add("props_depth",name,sprite_x,sprite_y,sw,sh,kind="sprite",sprite=path,**metadata)
        if collide:
            conditional = bool(state) and (stored or spec.state=="kitchen_pile" or key in ("basin","fallen_chair"))
            values = dict(repair_prop=state,after_repair=stored) if conditional else {}
            add("collision",name+" основание",x*TILE,y*TILE,fw*TILE,fd*TILE,**values)

    # Keep the existing room layout while replacing the catalog furniture.
    west_new = {("hoshi_"+name) for name in (
        "floor_art","bed_art","lantern_art","curtain_damage","peeling_plaster","moonlight","lantern_light"
    )}
    west_new |= {"Стена чулана","Тумбочка Хоши","Кровать Хоши","Прикроватный свет","Тапочки у кровати",
                 "Кардиган на ручке шкафа","hoshi_floor_barrier"}
    west_new |= {"Стол для проявки", "Скамья у входа", "Архивные полки"}
    catalog_props = {"Письменный стол", "Консоль с гостевой книгой", "Высокая картотека у западной стены",
                     "Напольные часы", "Часы", "Кухонная плита", "Мойка"}
    for layer in ("props_depth","lights","entities","collision"):
        objects=layers[layer]["objects"]
        replaced = west_new | catalog_props if layer in ("props_depth", "collision") else west_new
        objects[:]=[o for o in objects if o["name"] not in replaced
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
        ("drawer",13,20,"side"),("armchair",11,21,"side"),
        ("loose_top",13,21,"side"),("basin",2,12,"front"),
        ("mari_bed",12,16,"front"),("screen",10,18,"front"),
    ):
        place(key,x+east,y,facing)
    place("chair",east+2,15,"front",name="Запасной стул у стены",stored=True)
    place("basin",east,17,"side",name="Убранный таз",stored=True)
    for key,x,y,facing in (
        ("bed",2,7,"front"),("photo_desk",4,7,"front"),("photo_box",5,9,"side"),
    ):
        place(key,x,y,facing)
    place("photo_bench", 9, 5)
    place("waiting_bench", 19, 22, name="Скамья у входа")
    place("rolltop", 20, 6)
    place("guest_book", 16, 12)
    place("card_index", 17, 7)
    place("floor_clock_narrow", 25, 14)
    find("entities", "clock").update(x=404, y=241)
    place("stove_hoshi", 1, 19, name="Кухонная плита")
    place("kitchen_sink", 11, 20, name="Мойка Хоши")
    place("prep_table", 5, 18)
    for column in (18, 22):
        place("archive_shelf", column, 2)

    place("umbrella_stand", 17, 21)
    mount("wall_object", "wall_coat_rack", "1x2", 240, 304)
    mount("wall_object", "mirror", "1x2_broken", 496, 336)
    mount("wall_object", "sconce", "broken", 496, 288)
    mount("wall_object", "passage_lamp", "lit", 368, 176)
    find("entities", "mirror").update(x=481)
    find("lights", "Лампа у лестницы на чердак").update(x=376, y=195)
    mount("wall_object", "pipe", "3x1", 464, 112)
    mount("wall_object", "investigation_notes", "2x2", 400, 16)
    for x in range(9, 15):
        tile("walls", x, 2, masonry_gid["darkroom", 0, x%3])
        tile("walls", x, 3, masonry_gid["darkroom", 1, x%3])
    mount("hanging_object", "photo_line", "6x1", 144, 48)
    mount("hanging_object", "safelight", "2x1", 177, 60)

    origin=east*TILE
    world_sprite("Рама прохода в чулан",48,176,"door_frame",depth=-500)
    wall_sprite("Рабочая лампа", east+5, 10, 2, 1, "work_lamp", offset=-7,
                depth=-480, repair="kitchen_floor")
    world_sprite("Лужа у мойки",origin+29,195,"wet_floor",depth=-600,repair="kitchen_floor")
    world_sprite("Битая плитка",origin+48,208,"tile_patch",depth=-590,repair="kitchen_floor")
    world_sprite("Осколки посуды",origin+37,202,"shards",depth=-580,repair="kitchen_floor")
    world_sprite("Провал в полу у кровати Мари",701,237,"cracked_floor",depth=-500,repair="floor")
    for x in range(44, 47):
        tile("walls", x, 9, masonry_gid["mari_window", 0, x%3])
        tile("walls", x, 10, masonry_gid["mari_window", 1, x%3])
    mount("wall_object", "mari_window", "3x2", 704, 144, repair="window")
    for name, x, y, art in (
        ("Стопка коробок у стены",16,112,"boxes_stacked"),
        ("Открытые коробки",16,144,"boxes_open"),
        ("Коробки у порога",31,160,"boxes_open"),
        ("Стопка коробок в углу",78,160,"boxes_stacked"),
    ):
        w, h = clips[art]
        world_sprite(name,x,y+TILE-h,art)
        add("collision",name,x,y,min(w,TILE),TILE)
    mount("hanging_object", "cobweb", "2x2", 8, 96)
    mount("hanging_object", "cobweb", "1x1", 76, 96)
    mount("hanging_object", "cobweb", "1x1", 72, 141)
    world_sprite("Фонарь на столе",81,95,"lantern_front",depth=32,repair="lantern")

    # Put interaction rectangles on the near faces, on walkable tiles instead of walls.
    add("entities","mari_repair_leak",origin+35,185,23,7,kind="repair",repair_prop="kitchen_leak",interaction_distance=20)
    add("entities","mari_repair_tile",origin+48,209,15,14,kind="repair",repair_prop="kitchen_floor",interaction_distance=20)
    add("entities","mari_repair_pile",origin+176,311,9,23,kind="repair",repair_prop="kitchen_pile",interaction_distance=22)
    add("entities","mari_repair_floor",704,240,15,14,kind="repair",repair_prop="floor",interaction_distance=16)
    add("entities","mari_repair_window",720,176,14,6,kind="repair",repair_prop="window",interaction_distance=19)
    add("entities","mari_repair_bed",704,264,8,19,kind="repair",repair_prop="mari_bed",interaction_distance=17)
    add("entities","hoshi_repair_bed",64,140,6,16,kind="repair",repair_prop="bed",interaction_distance=17)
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
    (ROOT/"Palettes"/"mari_wing.gpl").write_text("\n".join(palette)+"\n")


if __name__=="__main__":
    build()
