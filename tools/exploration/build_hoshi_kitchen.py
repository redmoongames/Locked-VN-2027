#!/usr/bin/env python3
"""Build the mansion layout with Hoshi's kitchen and Mari's east room."""

import json
from copy import deepcopy
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2] / 'assets' / 'exploration'
ROOMS = ROOT / 'rooms'
ART = ROOT / 'hoshi_kitchen'
TILE = 16
FIRST_GID = 8192
WEST_REPAIRS = {
    'hoshi_floor_art': (24, 117), 'hoshi_floor_barrier': (34, 128),
    'hoshi_repair_floor': (34, 128), 'hoshi_bed_art': (72, 64),
    'hoshi_repair_bed': (83, 91), 'hoshi_lantern_art': (21, 65),
    'hoshi_repair_lantern': (22, 79), 'hoshi_lantern_light': (33, 84),
    'hoshi_curtain_damage': (47, 16), 'hoshi_repair_window': (57, 64),
    'hoshi_moonlight': (14, 64), 'hoshi_peeling_plaster': (20, 44),
    'hoshi_entrance': (64, 170), 'hoshi': (96, 142),
    'Прикроватный свет': (104, 100), 'Свет у ящика': (195, 86),
}


def write(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + '\n')


def fields(**values):
    kinds = {str: 'string', int: 'int', float: 'float', bool: 'bool'}
    return [dict(name=key, type=kinds[type(value)], value=value) for key, value in values.items()]


def properties(obj):
    return {entry['name']: entry['value'] for entry in obj.get('properties', ())}


def terrain():
    palettes = (
        ('#364040', '#424c4a', '#2b3336'),  # Kitchen stone.
        ('#2c3b3e', '#3c4b4c', '#243136'),  # Closet boards.
        ('#392529', '#4b2e33', '#2b1d23'),  # Darkroom tile.
        ('#3d333a', '#4b3b40', '#322b34'),  # Mari's floorboards.
    )
    atlas = Image.new('RGBA', (16 * 8, 16 * 3))
    for group, (base, grain, seam) in enumerate(palettes):
        for variant in range(4):
            img = Image.new('RGBA', (16, 16), base)
            draw = ImageDraw.Draw(img)
            period = 8 if group in (0, 2) else 4
            for row in range(0, 16, period):
                draw.line((0, row, 15, row), fill=seam)
                x = (variant * 5 + row * 3) % 16
                draw.line((x, row + 1, x, row + period - 1), fill=seam)
                start = (variant * 3 + row + 1) % 12
                draw.line((start, row + 1, start + 3, row + 1), fill=grain)
                draw.point(((start + 8) % 16, row + 2), fill=grain)
            i = group * 4 + variant
            atlas.paste(img, (i % 8 * 16, i // 8 * 16))
    for i, side in enumerate(('west', 'east', 'top', 'bottom', 'corner')):
        img = Image.new('RGBA', (16, 16), '#1b2029')
        draw = ImageDraw.Draw(img)
        if side in ('west', 'east'):
            x0, x1 = (10, 15) if side == 'west' else (0, 5)
            draw.rectangle((x0, 0, x1, 15), fill='#333846')
            draw.line((x0, 0, x0, 15), fill='#484a55')
        else:
            draw.rectangle((0, 2, 15, 6), fill='#363b48')
            draw.line((0, 2, 15, 2), fill='#525664')
        atlas.paste(img, (i * 16, 32))
    atlas.save(ART / 'terrain.png', optimize=True)
    write(ART / 'terrain.tsj', dict(type='tileset', name='Hoshi kitchen', tilewidth=16, tileheight=16,
                                   columns=8, tilecount=24, image='terrain.png', imagewidth=128, imageheight=48))


def darkroom_art():
    backdrop = Image.new('RGBA', (96, 44), '#38232d')
    d = ImageDraw.Draw(backdrop)
    d.rectangle((0, 0, 95, 4), fill='#251d28')
    d.line((0, 4, 95, 4), fill='#63313c')
    d.rectangle((0, 19, 95, 43), fill='#482b35')
    for y in range(20, 44, 8):
        d.line((0, y, 95, y), fill='#352631')
        for x in range(y % 12, 96, 12):
            d.line((x, y, x, y + 7), fill='#3c2a32')
    d.line((0, 42, 95, 42), fill='#643b43')
    backdrop.save(ART / 'darkroom_wall.png', optimize=True)

    line = Image.new('RGBA', (83, 25))
    d = ImageDraw.Draw(line)
    d.line([(0, 3), (19, 5), (41, 7), (64, 6), (81, 3)], fill='#a76c64')
    d.point((0, 3), fill='#d89b85'); d.point((81, 3), fill='#d89b85')
    for n, (x, y) in enumerate(((8, 5), (19, 6), (31, 7), (47, 7), (64, 6), (74, 5))):
        d.rectangle((x, y + 1, x + 7, y + 10), fill=('#d6ad96', '#bd9584')[n % 2])
        d.rectangle((x + 1, y + 2, x + 6, y + 7), fill=('#653441', '#50313a', '#71474a')[n % 3])
        d.line((x + 3, y + 2, x + 4, y + 6), fill='#9e665f')
        d.line((x + 3, y - 1, x + 3, y + 2), fill='#8e5b4b')
    line.save(ART / 'photo_line.png', optimize=True)

    desk = Image.new('RGBA', (83, 33)); d = ImageDraw.Draw(desk)
    d.polygon([(2, 4), (80, 4), (82, 19), (0, 19)], fill='#58404a', outline='#2f202b')
    d.line((3, 5, 79, 5), fill='#815555')
    d.rectangle((1, 19, 81, 25), fill='#493039', outline='#2e202a')
    for x in (4, 42, 75):
        d.rectangle((x, 25, x + 3, 32), fill='#51363c')
        d.line((x, 25, x, 32), fill='#70484c')
    for x, liquid in ((6, '#82454d'), (18, '#936467'), (30, '#66454e')):
        d.rectangle((x, 9, x + 10, 17), fill='#b78d79', outline='#7d6059')
        d.rectangle((x + 2, 11, x + 8, 15), fill=liquid)
        d.line((x + 3, 12, x + 6, 12), fill='#bd827d')
    # Instant camera and a small stack of already developed prints.
    d.rectangle((55, 9, 67, 16), fill='#b69a88', outline='#5b4145')
    d.rectangle((56, 13, 66, 16), fill='#48333c')
    d.ellipse((59, 10, 63, 14), fill='#302633', outline='#785664')
    d.rectangle((72, 10, 78, 16), fill='#cfae96')
    d.rectangle((73, 11, 77, 14), fill='#754b50')
    for x, y in ((43, 7), (47, 6), (50, 8)):
        d.rectangle((x, y, x + 2, y + 7), fill='#643c43')
        d.line((x, y, x + 2, y), fill='#b98472')
        d.line((x, y + 3, x + 2, y + 3), fill='#a56e62')
    desk.save(ART / 'photo_bench.png', optimize=True)

    lamp = Image.new('RGBA', (25, 16)); d = ImageDraw.Draw(lamp)
    d.line((11, 0, 11, 6), fill='#39313c', width=2)
    d.polygon([(8, 5), (15, 5), (20, 11), (4, 11)], fill='#7b2f3c', outline='#3e2530')
    d.line((6, 11, 18, 11), fill='#f18570', width=2)
    d.line((8, 13, 16, 13), fill='#a44449')
    lamp.save(ART / 'safelight.png', optimize=True)

    opening = Image.new('RGBA', (34, 22)); d = ImageDraw.Draw(opening)
    d.line((0, 3, 33, 3), fill='#84534e', width=3)
    for x, width in ((1, 6), (27, 6)):
        d.polygon([(x, 5), (x + width - 1, 5), (x + width - 2, 12), (x + width - 1, 20), (x, 21)], fill='#362433')
        d.line((x + 2, 6, x + 2, 20), fill='#66404b')
    d.line((2, 14, 6, 14), fill='#99685b'); d.line((27, 14, 31, 14), fill='#99685b')
    opening.save(ART / 'darkroom_entry.png', optimize=True)


def save_palette():
    colours = set()
    for path in ART.glob('*.png'):
        with Image.open(path) as image:
            data = image.convert('RGBA').tobytes()
            colours.update(tuple(data[i:i + 3]) for i in range(0, len(data), 4) if data[i + 3])
    lines = ['GIMP Palette', 'Name: Hoshi kitchen and darkroom', 'Columns: 8']
    lines.extend('{:3} {:3} {:3}'.format(*colour) for colour in sorted(colours))
    (ROOT / 'palettes' / 'hoshi_kitchen.gpl').write_text('\n'.join(lines) + '\n')


def build():
    ART.mkdir(exist_ok=True)
    terrain()
    darkroom_art()
    room = json.loads((ROOMS / 'mansion_props_320.tmj').read_text())
    layers = {l['name']: l for l in room['layers']}
    w = room['width']
    floor = layers['floor']['data']
    walls = layers['walls']['data']
    carpets = layers['carpets']['data']

    def add(layer, name, x, y, width, height, kind='', **values):
        obj = dict(id=room['nextobjectid'], name=name, x=x, y=y, width=width, height=height,
                   type=kind, visible=True, rotation=0, properties=fields(**values))
        room['nextobjectid'] += 1
        layers[layer]['objects'].append(obj)
        return obj

    def tile(x, y, palette):
        return FIRST_GID + palette * 4 + (x * 29 + y * 17 + x * y) % 4

    def lay(x, y, palette):
        index = x + w * y
        floor[index] = tile(x, y, palette)
        walls[index] = 0

    def wall(x, y, variant):
        index = x + w * y
        floor[index] = 0
        walls[index] = FIRST_GID + 16 + variant

    for y in range(4, 11):
        for x in range(1, 15):
            if x == 8:
                wall(x, y, 1)
            else:
                lay(x, y, 1 if x < 8 else 2)
        wall(0, y, 0)
        wall(15, y, 1)
    for x in range(15):
        wall(x, 3, 2)
        if x in (3, 4, 11, 12):
            lay(x, 11, 1 if x < 8 else 2)
        else:
            wall(x, 11, 2)
    for y in range(12, 23):
        for x in range(1, 15):
            if floor[x + w * y]:
                lay(x, y, 0)
    for y in range(11, 23):
        for x in range(32, 47):
            if floor[x + w * y]:
                lay(x, y, 3)
    west_rug = [(x, y, carpets[x + w * y]) for y in range(12, 23) for x in range(1, 15) if carpets[x + w * y]]
    for y in range(12, 23):
        for x in (*range(1, 15), *range(32, 47)):
            carpets[x + w * y] = 0
    for x, y, gid in west_rug:
        carpets[x + 32 + w * y] = gid
    room['tilesets'].append(dict(firstgid=FIRST_GID, source='../hoshi_kitchen/terrain.tsj'))

    collision = layers['collision']['objects']
    collision[:] = [o for o in collision if o['name'] != 'Стена или пустота']
    for y in range(room['height']):
        start = None
        for x in range(w + 1):
            if x < w and not floor[x + w * y]:
                if start is None:
                    start = x
            elif start is not None:
                add('collision', 'Стена или пустота', start * TILE, y * TILE, (x - start) * TILE, TILE)
                start = None

    by_layer = {name: {o['name']: o for o in layer.get('objects', [])} for name, layer in layers.items()}
    props = {properties(o).get('catalog_id'): o for o in layers['props_depth']['objects']}
    entities = by_layer['entities']
    for by_name in by_layer.values():
        for name, (x, y) in WEST_REPAIRS.items():
            if name in by_name:
                by_name[name].update(x=x, y=y)

    def relocate(key, x, y):
        obj = props[key]
        if solid := by_layer['collision'].get(obj['name']):
            solid.update(x=solid['x'] + x - obj['x'], y=solid['y'] + y - obj['y'])
        obj.update(x=x, y=y)

    def prop_copy(key, name, x, y):
        original = props[key]
        obj = deepcopy(original)
        obj.update(name=name, x=x, y=y, id=room['nextobjectid'])
        obj['properties'] = [p for p in obj['properties'] if p['name'] != 'catalog_id']
        room['nextobjectid'] += 1
        layers['props_depth']['objects'].append(obj)

    relocate('counter', 29, 200)
    relocate('two_saucers', 59, 207)
    relocate('folded_napkins', 82, 204)
    relocate('table', 598, 263)
    relocate('card_lamp', 599, 256)
    relocate('card_case', 617, 261)
    relocate('portrait_deck', 633, 273)
    relocate('pulled_chair', 651, 264)
    relocate('display_cabinet', 605, 150)
    relocate('display_china', 609, 178)
    relocate('slippers', 99, 138)
    relocate('hanging_cardigan', 23, 55)
    relocate('photo_box', 222, 113)
    entities['hoshi_box'].update(x=225, y=116)
    entities['mari_cards'].update(x=632, y=287)
    by_layer['lights']['Карточный стол'].update(x=615, y=278)
    by_layer['spawns']['mari'].update(x=680, y=296)
    props['bed']['visible'] = props['drawn_curtain']['visible'] = True
    prop_copy('bedside_table', 'Тумбочка Хоши', 24, 82)
    add('collision', 'Тумбочка Хоши', 24, 89, 15, 16)
    add('collision', 'Кровать Хоши', 84, 94, 31, 30)

    def set_npc(name, x, y, lines):
        actor = entities[name]
        foot = properties(actor)['foot_offset']
        actor.update(x=x - actor['width'] / 2, y=y - actor['height'] - foot)
        dialogue = next(p for p in actor['properties'] if p['name'] == 'dialogue')
        old = json.loads(dialogue['value'])
        for entry, line in zip(old, lines):
            entry['text'] = line
        dialogue['value'] = json.dumps(old, ensure_ascii=False)

    set_npc('npc_redhead', 134, 258, (
        'Я здесь. Плита опять еле греет, но чай ещё горячий.',
        'Слева за стойкой мой чулан. А за тёмной портьерой — фотолаборатория.',
        'Можешь зайти. Только оставь красный свет как есть.',
    ))
    set_npc('npc_mari', 680, 283, (
        'Проходи. Стол я переставила сюда, из кухни.',
        'Хоши осталась там. Говорит, ей так ближе к её снимкам.',
        'Если сядешь за стол, колоду оставь мне.',
    ))

    wall_art = by_layer['props_depth']['hoshi_north_wall']
    wall_art['name'] = 'Северная стена комнаты Мари'
    Image.open(ROOT / 'hoshi_repairs' / 'north_wall.png').crop((0, 0, 112, 48)).save(ART / 'closet_wall.png')

    def sprite(name, asset, x, y, width, height, depth=0):
        add('props_depth', name, x, y, width, height, 'sprite', sprite=f'hoshi_kitchen/{asset}.png', depth_offset=depth)

    sprite('Стена чулана', 'closet_wall', 16, 16, 112, 48, -400)
    sprite('Стена фотолаборатории', 'darkroom_wall', 144, 24, 96, 44, -400)
    sprite('Полароиды на прищепках', 'photo_line', 150, 43, 83, 25, -100)
    sprite('Стол для проявки', 'photo_bench', 149, 70, 83, 33)
    add('collision', 'Стол для проявки', 150, 83, 80, 19)
    sprite('Красный фонарь', 'safelight', 169, 50, 25, 16, -100)
    sprite('Светозащитная портьера', 'darkroom_entry', 175, 164, 34, 22, -9)
    add('atmosphere', 'Камера фотолаборатории', 144, 64, 96, 107, 'camera_focus', anchor_y=67)
    add('props_depth', 'Кухонная плита', 20, 286, 24, 32, 'sprite', sprite='comparison/320/oven.png')
    add('collision', 'Кухонная плита', 22, 303, 20, 15)
    add('props_depth', 'Мойка', 178, 319, 32, 24, 'sprite', sprite='comparison/320/sink.png')
    add('collision', 'Мойка', 180, 328, 30, 15)
    add('lights', 'Красный свет над кюветами', 185, 87, 0, 0, 'light', color='#ff3b48', radius=40.0, intensity=2.2, enabled=True)
    add('lights', 'Отражение на красном полу', 193, 128, 0, 0, 'light', color='#d13e43', radius=29.0, intensity=1.1, enabled=True)
    add('lights', 'Тёплый свет на кухне', 92, 240, 0, 0, 'light', color='#d6ac79', radius=40.0, intensity=1.2, enabled=True)
    add('lights', 'Свет у кровати Мари', 720, 229, 0, 0, 'light', color='#be9aa5', radius=42.0, intensity=.94, enabled=True)
    # Colour the existing light at the photo box to match its new room.
    next(p for p in by_layer['lights']['Свет у ящика']['properties'] if p['name'] == 'color')['value'] = '#bf4a53'
    add('entities', 'darkroom_trays', 159, 99, 21, 7, 'inspect', interaction_distance=18,
        message='Три кюветы. Хоши расставила их по порядку, чтобы ничего не перепутать в красном свете.')
    add('entities', 'darkroom_camera', 203, 98, 21, 7, 'inspect', interaction_distance=18,
        message='Полароид и пачка кассет. На снимках над столом — кухня, чулан и дверь, которой Макс пока не видел.')
    add('spawns', 'hoshi_kitchen', 196, 279, 0, 0)
    add('spawns', 'darkroom', 192, 128, 0, 0)
    from mansion_patrols import add_patrols
    add_patrols(room)
    save_palette()
    write(ROOMS / 'mansion_hoshi_kitchen_320.tmj', room)


if __name__ == '__main__':
    build()
