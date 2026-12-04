#!/usr/bin/env python3
"""Build the upstairs Mari room PNGs, catalog, and review pack."""

import argparse
import json
from dataclasses import dataclass
from functools import partial
from html import escape
from math import ceil
from os.path import relpath
from pathlib import Path
from typing import Callable
from zipfile import ZIP_DEFLATED, ZipFile

from PIL import Image, ImageDraw, ImageFont

import mari_room_art as art
from mari_wing_art import TILE

ROOT = Path(__file__).resolve().parents[2]
EXPLORATION = ROOT / 'Assets' / 'Mansion'
DEFAULT_ASSETS = EXPLORATION / 'Locations/Mari-Room'
DEFAULT_REVIEW = ROOT / 'Output' / 'Mari-Room-Sprites'
VIEWS = ('front', 'side')
CONCEPTS = (
    ('cards', 'Карточный салон'), ('roses', 'Журнал роз'), ('screen', 'За ширмой'),
    ('archive', 'Личный архив'), ('repair', 'Комната в ремонте'),
)
CONCEPT_BY_ID = dict(CONCEPTS)
COMMON = tuple(CONCEPT_BY_ID)
GROUPS = {
    'wall_objects': 'Настенные объекты',
    'objects': 'Напольная мебель',
    'floor_objects': 'Предметы и декор на полу',
}
VIEW_LABELS = {'front': 'Спереди', 'side': 'Сбоку'}


@dataclass(frozen=True)
class Prop:
    id: str
    name: str
    category: str
    concepts: tuple[str, ...]
    dimensions: tuple[int, ...]
    artist: Callable
    collision: bool = True
    source: str = ''

    def render(self, facing):
        side = facing == 'side'
        if self.category == 'wall_objects':
            width, height, side_width, side_height = self.dimensions
            return art.draw_wall((width, height), (side_width, side_height), self.artist, facing), None
        width, depth = self.dimensions[:2]
        footprint = (depth, width) if side else (width, depth)
        if self.category == 'floor_objects':
            raw = self.artist()
            return (raw.transpose(Image.Transpose.ROTATE_90) if side else raw), footprint
        if self.source:
            return self.artist(facing), footprint
        return art.draw_furniture_cells(self.dimensions, self.artist, facing), footprint


def native(name, facing, *, frame=None, width=None):
    with Image.open(EXPLORATION / 'Props/Sprites/objects' / name / (facing + '.png')) as source:
        image = source.convert('RGBA')
    if frame is None:
        return image
    left = frame * width
    if left + width > image.width:
        raise ValueError(f'Frame {frame} is out of bounds for {name} {facing}')
    return image.crop((left, 0, left + width, image.height))


def wall(key, label, concepts, dims, artist):
    return Prop(key, label, 'wall_objects', concepts, dims, artist, collision=False)


def furniture(key, label, concepts, dims, artist, *, source=''):
    return Prop(key, label, 'objects', concepts, dims, artist, source=source)


def floor(key, label, concepts, dims, artist, *, collision=False):
    return Prop(key, label, 'floor_objects', concepts, dims, artist, collision=collision)


PROPS = (
    wall('blue_window', 'Окно с голубым стеклом', COMMON, (3, 2, 1, 3), art.window),
    wall('brass_sconce', 'Латунное бра, зажжено', COMMON, (1, 1, 1, 1), partial(art.sconce, lit=True)),
    wall('brass_sconce_unlit', 'Латунное бра, погашено', COMMON, (1, 1, 1, 1), partial(art.sconce, lit=False)),
    wall('rose_herbarium', 'Гербарий роз под стеклом', ('roses',), (2, 2, 1, 2), partial(art.wall_frame, subject='herbarium')),
    wall('rose_medallion', 'Медальон с розой', ('cards', 'repair'), (1, 2, 1, 2), partial(art.wall_frame, subject='portrait')),
    wall('oval_mirror', 'Овальное зеркало в латунной раме', ('screen',), (2, 2, 1, 2), art.mirror),
    wall('book_shelf', 'Узкая полка с книгами', ('roses', 'archive'), (3, 1, 1, 3), art.shelf),
    wall('rose_notes', 'Заметки об уходе за розами', ('roses', 'archive'), (2, 1, 1, 2), art.notes),
    furniture('blue_bed', 'Резная двуспальная кровать', COMMON, (3, 3),
              partial(native, 'mari_bed', frame=28, width=48), source='mari_bed, frame 28'),
    furniture('stone_raven', 'Каменный ворон на постаменте', COMMON, (1, 1),
              partial(native, 'mari_raven/without_key'), source='mari_raven/without_key'),
    furniture('stone_raven_key', 'Каменный ворон с ключом', COMMON, (1, 1),
              partial(native, 'mari_raven/with_key'), source='mari_raven/with_key'),
    furniture('card_table', 'Карточный стол с лампой и фишками', ('cards',), (3, 2, 24), art.card_table),
    furniture('card_table_unfinished', 'Стол с незаконченной партией', ('repair',), (3, 2, 24), partial(art.card_table, unfinished=True)),
    furniture('chair_rose', 'Стул с бордовой обивкой', ('cards', 'repair'), (1, 1, 18), partial(art.velvet_chair, slate=False)),
    furniture('chair_slate', 'Стул с синей обивкой', ('cards', 'roses'), (1, 1, 18), partial(art.velvet_chair, slate=True)),
    furniture('card_cabinet', 'Шкафчик для колод', ('cards', 'repair'), (3, 1, 22), partial(art.cabinet, style='cards')),
    furniture('nightstand', 'Прикроватная тумба', ('cards', 'archive'), (1, 1, 18), partial(art.cabinet, style='nightstand')),
    furniture('botanical_desk', 'Стол с журналом роз и ножницами', ('roses',), (3, 2, 31), art.botanical_desk),
    furniture('plant_stand', 'Подставка для горшка и вазы', ('roses',), (2, 2, 28), art.plant_stand),
    furniture('rose_vase_stand', 'Напольная ваза с розами', ('cards', 'roses'), (1, 1, 30), art.rose_stand),
    furniture('stool', 'Круглый табурет', ('roses', 'screen'), (1, 1, 12), art.stool),
    furniture('folding_screen', 'Створчатая ширма', ('screen',), (3, 1, 30), art.folding_screen),
    furniture('wardrobe', 'Высокий платяной шкаф', ('screen',), (3, 1, 44), partial(art.cabinet, style='wardrobe')),
    furniture('vanity', 'Туалетный столик с флаконами', ('screen',), (3, 2, 23), art.vanity),
    furniture('travel_trunk', 'Дорожный сундук с биркой', ('screen',), (2, 1, 15), art.trunk),
    furniture('card_console', 'Узкая консоль с колодой', ('screen',), (2, 1, 18), art.console),
    furniture('secretary', 'Секретер с письмами и лампой', ('archive',), (4, 2, 37), art.secretary),
    furniture('bookcase', 'Книжный шкаф', ('archive',), (4, 1, 35), art.bookcase),
    furniture('reading_chair', 'Кресло для чтения с пледом', ('archive',), (2, 2, 28), art.armchair),
    furniture('reading_table', 'Круглый столик с чашкой и книгой', ('archive',), (1, 1, 16), art.reading_table),
    furniture('covered_furniture', 'Стол под защитной тканью', ('repair',), (2, 2, 24), art.covered),
    floor('wine_rug', 'Бордовый ковёр', ('cards', 'screen'), (5, 4), partial(art.rug, 5, 4, False)),
    floor('blue_rug', 'Синий ковёр', ('roses', 'archive'), (4, 4), partial(art.rug, 4, 4, True)),
    floor('damaged_boards', 'Повреждённые доски с провалом', ('repair',), (3, 2), art.damaged_boards, collision=True),
    floor('repaired_boards', 'Залатанный участок пола', ('repair',), (3, 2), art.repaired_boards),
    floor('spare_planks', 'Запасные доски', ('repair',), (2, 1), art.spare_planks),
    floor('rolled_rug', 'Свёрнутый ковёр', ('repair',), (2, 1), art.rolled_rug),
)


def write_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


def properties(**values):
    kinds = {str: 'string', int: 'int', bool: 'bool'}
    return [{'name': key, 'type': kinds[type(value)], 'value': value} for key, value in values.items()]


def terrain(assets):
    entries = list(art.terrain_entries())
    columns = 8
    atlas = Image.new('RGBA', (columns*TILE, ceil(len(entries)/columns)*TILE))
    tiles = []
    for i, (material, variant, facing, image) in enumerate(entries):
        x, y = i % columns * TILE, i // columns * TILE
        atlas.paste(image, (x, y))
        tiles.append({'id': i, 'type': 'mari_' + material, 'properties': properties(
            material=material, variant=variant, facing=facing),
        })
    atlas.save(assets / 'terrain.png', optimize=True)
    write_json(assets / 'terrain.tsj', {
        'type': 'tileset', 'name': 'Комната Мари · второй этаж', 'version': '1.10',
        'tiledversion': '1.11.0', 'tilewidth': TILE, 'tileheight': TILE,
        'tilecount': len(tiles), 'columns': columns, 'spacing': 0, 'margin': 0,
        'image': 'terrain.png', 'imagewidth': atlas.width, 'imageheight': atlas.height, 'tiles': tiles,
    })
    return entries


def export_props(assets):
    groups = {category: {} for category in GROUPS}
    for prop in PROPS:
        item = {'name': prop.name, 'concepts': list(prop.concepts), 'solid': prop.collision, 'views': {}}
        if prop.source:
            item['source'] = 'Assets/Mansion/Props/Sprites/objects/' + prop.source
        for facing in VIEWS:
            raw, footprint = prop.render(facing)
            if not raw.getbbox():
                raise ValueError(f'Empty sprite {prop.id}/{facing}')
            width, height = (ceil(edge/TILE)*TILE for edge in raw.size)
            sprite = Image.new('RGBA', (width, height))
            sprite.alpha_composite(raw, (0, height-raw.height))
            relative = Path(prop.category) / prop.id / (facing + '.png')
            path = assets / relative
            path.parent.mkdir(parents=True, exist_ok=True)
            sprite.save(path, optimize=True)
            view = {'sprite': relative.as_posix(), 'size_px': [width, height],
                    'size_cells': [width//TILE, height//TILE], 'anchor_px': [0, height]}
            if footprint:
                view['footprint_cells'] = list(footprint)
                view['footprint_origin_px'] = [0, height-footprint[1]*TILE]
            item['views'][facing] = view
        groups[prop.category][prop.id] = item
    catalog = {'tile_size_px': TILE, 'terrain': 'terrain.tsj', 'concepts': CONCEPT_BY_ID, **groups}
    write_json(assets / 'catalog.json', catalog)
    return catalog


def dimensions(view):
    return ' × '.join(map(str, view['size_cells']))


def base_dimensions(view):
    return ' × '.join(map(str, view['footprint_cells'])) if 'footprint_cells' in view else ''


def manual(catalog, tiles, assets):
    lines = [
        '# Комната Мари · спрайты второго этажа', '',
        f'Сетка {TILE} × {TILE} px. {len(tiles)} тайлов и {len(PROPS)} объектов в двух ракурсах.', '',
        '- `terrain.tsj` открывается как внешний тайлсет Tiled. `terrain.png` лежит рядом.',
        '- `catalog.json` содержит пути к PNG, ракурсы, размеры, основания и список концептов.',
        '- Размер спрайта записан как ширина × высота холста. Основание мебели записано как ширина × глубина по полу.',
        '- Начало отсчёта PNG находится в левом верхнем углу. `anchor_px` задаёт нижний левый угол, `footprint_origin_px` — верхний левый угол основания в пределах холста.',
        '- PNG размещаются как объекты `sprite` в `props_depth`. В свойстве `sprite` указывается путь от `Assets/Mansion`, например `Locations/Mari-Room/objects/blue_bed/front.png`. Для плоского декора задаётся `depth_offset` = минус высота спрайта минус 1, чтобы он рисовался под персонажами. `solid` обозначает предлагаемую коллизию на площади основания.',
        '- `front` — фронтальный ракурс. `side` — вид при повороте мебели на 90°, профиль настенного предмета или повёрнутый плоский декор. Основание мебели разворачивается вместе с предметом.',
        '- `stone_raven` и `stone_raven_key` — два состояния одного объекта. `damaged_boards` и `repaired_boards` занимают одинаковый участок пола.', '',
    ]
    for category, label in GROUPS.items():
        lines.extend([f'## {label}', '', '| Объект | Спереди | Сбоку | Основание спереди | Основание сбоку |',
                      '| --- | --- | --- | --- | --- |'])
        for item in catalog[category].values():
            front, side = (item['views'][facing] for facing in VIEWS)
            lines.append(f"| {item['name']} | [{dimensions(front)}]({front['sprite']}) | [{dimensions(side)}]({side['sprite']}) | {base_dimensions(front)} | {base_dimensions(side)} |")
        lines.append('')
    (assets / 'README.md').write_text('\n'.join(lines), encoding='utf-8')


def font(size, bold=False):
    filename = 'Montserrat-Black.ttf' if bold else 'Montserrat-Regular.ttf'
    return ImageFont.truetype(str(ROOT / 'Assets' / 'Fonts' / filename), size)


def title_in(draw, x, y, title, max_width):
    for size in (19, 17, 15, 13):
        face = font(size, True)
        if draw.textlength(title, font=face) <= max_width:
            break
    draw.text((x, y), title, font=face, fill='#f1e7dd')


def sprite_sheet(filename, label, rows, assets):
    columns, card_width, card_height, gap = 3, 400, 327, 16
    margin = 24
    width = 2*margin+columns*card_width+(columns-1)*gap
    height = 88+ceil(len(rows)/columns)*(card_height+gap)
    board = Image.new('RGBA', (width,height), '#171820')
    d = ImageDraw.Draw(board)
    d.text((margin,19), label, font=font(27, True), fill='#f0e2d5')
    d.text((margin,56), 'Комната Мари  /  спереди и сбоку  /  сетка 16 × 16 px', font=font(15), fill='#c9b9ba')
    for i, item in enumerate(rows):
        left = margin+i%columns*(card_width+gap)
        top = 83+i//columns*(card_height+gap)
        right = left+card_width-1
        d.rounded_rectangle((left,top,right,top+card_height), radius=7, fill='#21212b', outline='#4f414c')
        title_in(d, left+13, top+11, item['name'], card_width-28)
        for j, facing in enumerate(VIEWS):
            v = item['views'][facing]
            panel_x = left+11+j*(card_width//2-3)
            panel_y = top+43
            panel_width, panel_height = 182, 232
            d.rectangle((panel_x,panel_y,panel_x+panel_width,panel_y+panel_height), fill='#2d2734')
            with Image.open(assets/v['sprite']) as source:
                scale = min(3, panel_width//source.width, panel_height//source.height)
                enlarged = source.resize((source.width*scale,source.height*scale), Image.Resampling.NEAREST)
            x = panel_x+(panel_width-enlarged.width)//2
            y = panel_y+(panel_height-enlarged.height)//2
            for grid_x in range(x, x+enlarged.width+1, TILE*scale):
                d.line((grid_x,y,grid_x,y+enlarged.height), fill='#453743')
            for grid_y in range(y, y+enlarged.height+1, TILE*scale):
                d.line((x,grid_y,x+enlarged.width,grid_y), fill='#453743')
            board.alpha_composite(enlarged, (x,y))
            d.text((panel_x, top+281), f"{VIEW_LABELS[facing]} · {dimensions(v)} кл.", font=font(14, True), fill='#f0dfd6')
            base = base_dimensions(v)
            if base:
                d.text((panel_x, top+302), 'Основание ' + base, font=font(13), fill='#c5adb3')
    board.convert('RGB').save(filename, optimize=True)


def terrain_sheet(filename, entries):
    labels = ('Доски · вдоль комнаты', 'Доски · поперёк комнаты',
              'Обои · фасад и боковая стена', 'Деревянные панели · фасад и боковая стена',
              'Карниз, плинтус, порог, кромка лестницы · по два ракурса', 'Бордовый и синий ковер · центр, край, угол, бахрома')
    board = Image.new('RGB', (822,731), '#171820')
    d = ImageDraw.Draw(board)
    d.text((24,16), 'Тайлы комнаты Мари', font=font(28, True), fill='#f0e2d5')
    d.text((24,54), f'{len(entries)} тайлов на сетке 16 × 16 px', font=font(15), fill='#c9b9ba')
    for row, label in enumerate(labels):
        top = 88+row*105
        d.text((24,top), label, font=font(15, True), fill='#e8d7ce')
        for col in range(8):
            i = row*8+col
            obj = entries[i][3].resize((64,64), Image.Resampling.NEAREST)
            x,y = 24+col*99,top+23
            d.rectangle((x,y,x+64,y+64),fill='#302732',outline='#574152')
            board.paste(obj, (x,y), obj)
            d.text((x+69,y+49), str(i), font=font(11), fill='#b7a4a8')
    board.save(filename, optimize=True)


GALLERY_STYLE = '''
:root {color-scheme:dark; background:#171820; color:#f0e4d8; font:16px/1.5 system-ui,sans-serif}
body {max-width:1280px; margin:auto; padding:32px clamp(14px,4vw,36px)}
a {color:#ebc39f; text-underline-offset:.2em}
a:focus-visible {outline:2px solid #e6bf9a; outline-offset:3px}
h1,h2 {font:normal clamp(1.7rem,4vw,2.4rem)/1.15 Georgia,serif; margin:.2em 0}
h3 {margin:0 0 .45rem; line-height:1.25; font-size:1.03rem}
header,section {margin-bottom:1.4rem; padding-bottom:1.2rem; border-bottom:1px solid #4d3e4b}
p {max-width:77ch; color:#d5c6c5}
nav,.files {display:flex; gap:.3rem 1rem; flex-wrap:wrap; margin:.85rem 0}
.catalog {display:grid; grid-template-columns:repeat(auto-fit,minmax(min(100%,345px),1fr)); gap:12px; margin-top:.8rem}
article {background:#23222c; padding:13px; border:1px solid #4d3e4b; border-radius:7px}
.views {display:grid; grid-template-columns:1fr 1fr; gap:9px}
figure {margin:0; min-width:0}
figure a {display:grid; place-items:center; background:#302835; min-height:180px; border-radius:4px}
figure img {image-rendering:pixelated; display:block; object-fit:contain; height:auto; max-width:98%; max-height:172px}
figcaption {font-size:.87rem; margin:.3em 0}
figcaption small {display:block; color:#d5c6c5}
article p {margin:.3rem 0 0; font-size:.8rem}
.terrain img {width:min(100%,822px); height:auto; display:block; margin-top:1rem}
'''


def gallery(catalog, review, assets, tiles):
    prefix = Path(relpath(assets, review)).as_posix()
    count = len(PROPS)
    parts = ['<!doctype html><html lang="ru"><meta charset="utf-8">',
             '<meta name="viewport" content="width=device-width, initial-scale=1">',
             '<title>Комната Мари · тайлы и спрайты</title>', f'<style>{GALLERY_STYLE}</style>',
             '<header><h1>Комната Мари</h1>',
             f'<p>Пак для пяти концептов второго этажа. {len(tiles)} тайлов и {count} объектов, каждый в двух ракурсах. Сетка 16 × 16 px.</p>',
             '<p>Под каждым PNG указаны ширина и высота холста. У напольных объектов также указано основание, которое занимает предмет на карте.</p>',
             '<div class="files"><a href="mari-room-sprites.zip">Скачать пак ZIP</a>',
             f'<a href="{escape(prefix)}/catalog.json">Каталог JSON</a>',
             f'<a href="{escape(prefix)}/terrain.tsj">Тайлсет Tiled</a></div>',
             '<nav aria-label="Разделы пака"><a href="#terrain">Тайлы</a>']
    parts.extend(f'<a href="#{category}">{label}</a>' for category,label in GROUPS.items())
    parts.extend(['</nav></header><main>', '<section class="terrain" id="terrain"><h2>Тайлы</h2>',
                  '<a href="terrain-preview.png"><img src="terrain-preview.png" alt="Доски, обои, панели, обрамления, пороги и ковровые тайлы"></a></section>'])
    for category, label in GROUPS.items():
        parts.append(f'<section id="{category}"><h2>{label}</h2><div class="catalog">')
        for item in catalog[category].values():
            parts.append(f'<article><h3>{escape(item["name"])}</h3><div class="views">')
            for facing, v in item['views'].items():
                link = escape(prefix + '/' + v['sprite'])
                base = base_dimensions(v)
                bounds = f'<small>Основание {base} кл.</small>' if base else ''
                parts.append(f'<figure><a href="{link}"><img src="{link}" width="{v["size_px"][0]*3}" height="{v["size_px"][1]*3}" loading="lazy" alt="{escape(item["name"])} · {VIEW_LABELS[facing].lower()}"></a><figcaption>{VIEW_LABELS[facing]} · {dimensions(v)} кл.{bounds}</figcaption></figure>')
            concepts = ', '.join(CONCEPT_BY_ID[key] for key in item['concepts']) if item['concepts'] != list(COMMON) else 'Все пять концептов'
            parts.append(f'</div><p>{concepts}</p></article>')
        parts.append('</div></section>')
    parts.append('</main></html>')
    (review / 'index.html').write_text('\n'.join(parts) + '\n', encoding='utf-8')


def pack(catalog, tiles, assets, review):
    sheets = (
        ('wall-sprites.png', GROUPS['wall_objects'], list(catalog['wall_objects'].values())),
        ('furniture-shared-and-cards.png', 'Кровать, ворон, салон и розы', list(catalog['objects'].values())[:13]),
        ('furniture-screen-and-archive.png', 'Ширма, архив и накрытая мебель', list(catalog['objects'].values())[13:]),
        ('floor-sprites.png', GROUPS['floor_objects'], list(catalog['floor_objects'].values())),
    )
    terrain_sheet(review / 'terrain-preview.png', tiles)
    for filename, title, items in sheets:
        sprite_sheet(review / filename, title, items, assets)
    gallery(catalog, review, assets, tiles)
    with ZipFile(review / 'mari-room-sprites.zip', mode='w', compression=ZIP_DEFLATED) as archive:
        asset_files = [assets / name for name in ('README.md', 'catalog.json', 'terrain.png', 'terrain.tsj')]
        for category in GROUPS:
            for item in catalog[category].values():
                asset_files.extend(assets / view['sprite'] for view in item['views'].values())
        for path in asset_files:
            archive.write(path, 'Locations/Mari-Room/' + path.relative_to(assets).as_posix())
        for filename in ('terrain-preview.png', *(name for name,_,_ in sheets)):
            archive.write(review / filename, 'preview/' + filename)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--assets', type=Path, default=DEFAULT_ASSETS)
    parser.add_argument('--review', type=Path, default=DEFAULT_REVIEW)
    args = parser.parse_args()
    assets_path, review_path = args.assets.resolve(), args.review.resolve()
    assets_path.mkdir(parents=True, exist_ok=True)
    review_path.mkdir(parents=True, exist_ok=True)
    tiles = terrain(assets_path)
    catalog = export_props(assets_path)
    manual(catalog, tiles, assets_path)
    pack(catalog, tiles, assets_path, review_path)
    print(f'{len(tiles)} tiles, {len(PROPS)} objects, {len(PROPS)*len(VIEWS)} paired PNG sprites')


if __name__ == '__main__':
    main()
