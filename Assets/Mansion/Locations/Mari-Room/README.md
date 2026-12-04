# Комната Мари · спрайты второго этажа

Сетка 16 × 16 px. 48 тайлов и 37 объектов в двух ракурсах.

- `terrain.tsj` открывается как внешний тайлсет Tiled. `terrain.png` лежит рядом.
- `catalog.json` содержит пути к PNG, ракурсы, размеры, основания и список концептов.
- Размер спрайта записан как ширина × высота холста. Основание мебели записано как ширина × глубина по полу.
- Начало отсчёта PNG находится в левом верхнем углу. `anchor_px` задаёт нижний левый угол, `footprint_origin_px` — верхний левый угол основания в пределах холста.
- PNG размещаются как объекты `sprite` в `props_depth`. В свойстве `sprite` указывается путь от `Assets/Mansion`, например `Locations/Mari-Room/objects/blue_bed/front.png`. Для плоского декора задаётся `depth_offset` = минус высота спрайта минус 1, чтобы он рисовался под персонажами. `solid` обозначает предлагаемую коллизию на площади основания.
- `front` — фронтальный ракурс. `side` — вид при повороте мебели на 90°, профиль настенного предмета или повёрнутый плоский декор. Основание мебели разворачивается вместе с предметом.
- `stone_raven` и `stone_raven_key` — два состояния одного объекта. `damaged_boards` и `repaired_boards` занимают одинаковый участок пола.

## Настенные объекты

| Объект | Спереди | Сбоку | Основание спереди | Основание сбоку |
| --- | --- | --- | --- | --- |
| Окно с голубым стеклом | [3 × 2](wall_objects/blue_window/front.png) | [1 × 3](wall_objects/blue_window/side.png) |  |  |
| Латунное бра, зажжено | [1 × 1](wall_objects/brass_sconce/front.png) | [1 × 1](wall_objects/brass_sconce/side.png) |  |  |
| Латунное бра, погашено | [1 × 1](wall_objects/brass_sconce_unlit/front.png) | [1 × 1](wall_objects/brass_sconce_unlit/side.png) |  |  |
| Гербарий роз под стеклом | [2 × 2](wall_objects/rose_herbarium/front.png) | [1 × 2](wall_objects/rose_herbarium/side.png) |  |  |
| Медальон с розой | [1 × 2](wall_objects/rose_medallion/front.png) | [1 × 2](wall_objects/rose_medallion/side.png) |  |  |
| Овальное зеркало в латунной раме | [2 × 2](wall_objects/oval_mirror/front.png) | [1 × 2](wall_objects/oval_mirror/side.png) |  |  |
| Узкая полка с книгами | [3 × 1](wall_objects/book_shelf/front.png) | [1 × 3](wall_objects/book_shelf/side.png) |  |  |
| Заметки об уходе за розами | [2 × 1](wall_objects/rose_notes/front.png) | [1 × 2](wall_objects/rose_notes/side.png) |  |  |

## Напольная мебель

| Объект | Спереди | Сбоку | Основание спереди | Основание сбоку |
| --- | --- | --- | --- | --- |
| Резная двуспальная кровать | [3 × 4](objects/blue_bed/front.png) | [3 × 4](objects/blue_bed/side.png) | 3 × 3 | 3 × 3 |
| Каменный ворон на постаменте | [1 × 3](objects/stone_raven/front.png) | [1 × 3](objects/stone_raven/side.png) | 1 × 1 | 1 × 1 |
| Каменный ворон с ключом | [1 × 3](objects/stone_raven_key/front.png) | [1 × 3](objects/stone_raven_key/side.png) | 1 × 1 | 1 × 1 |
| Карточный стол с лампой и фишками | [3 × 4](objects/card_table/front.png) | [2 × 5](objects/card_table/side.png) | 3 × 2 | 2 × 3 |
| Стол с незаконченной партией | [3 × 4](objects/card_table_unfinished/front.png) | [2 × 5](objects/card_table_unfinished/side.png) | 3 × 2 | 2 × 3 |
| Стул с бордовой обивкой | [1 × 3](objects/chair_rose/front.png) | [1 × 3](objects/chair_rose/side.png) | 1 × 1 | 1 × 1 |
| Стул с синей обивкой | [1 × 3](objects/chair_slate/front.png) | [1 × 3](objects/chair_slate/side.png) | 1 × 1 | 1 × 1 |
| Шкафчик для колод | [3 × 3](objects/card_cabinet/front.png) | [1 × 5](objects/card_cabinet/side.png) | 3 × 1 | 1 × 3 |
| Прикроватная тумба | [1 × 3](objects/nightstand/front.png) | [1 × 3](objects/nightstand/side.png) | 1 × 1 | 1 × 1 |
| Стол с журналом роз и ножницами | [3 × 4](objects/botanical_desk/front.png) | [2 × 5](objects/botanical_desk/side.png) | 3 × 2 | 2 × 3 |
| Подставка для горшка и вазы | [2 × 4](objects/plant_stand/front.png) | [2 × 4](objects/plant_stand/side.png) | 2 × 2 | 2 × 2 |
| Напольная ваза с розами | [1 × 3](objects/rose_vase_stand/front.png) | [1 × 3](objects/rose_vase_stand/side.png) | 1 × 1 | 1 × 1 |
| Круглый табурет | [1 × 2](objects/stool/front.png) | [1 × 2](objects/stool/side.png) | 1 × 1 | 1 × 1 |
| Створчатая ширма | [3 × 3](objects/folding_screen/front.png) | [1 × 5](objects/folding_screen/side.png) | 3 × 1 | 1 × 3 |
| Высокий платяной шкаф | [3 × 4](objects/wardrobe/front.png) | [1 × 6](objects/wardrobe/side.png) | 3 × 1 | 1 × 3 |
| Туалетный столик с флаконами | [3 × 4](objects/vanity/front.png) | [2 × 5](objects/vanity/side.png) | 3 × 2 | 2 × 3 |
| Дорожный сундук с биркой | [2 × 2](objects/travel_trunk/front.png) | [1 × 3](objects/travel_trunk/side.png) | 2 × 1 | 1 × 2 |
| Узкая консоль с колодой | [2 × 3](objects/card_console/front.png) | [1 × 4](objects/card_console/side.png) | 2 × 1 | 1 × 2 |
| Секретер с письмами и лампой | [4 × 5](objects/secretary/front.png) | [2 × 7](objects/secretary/side.png) | 4 × 2 | 2 × 4 |
| Книжный шкаф | [4 × 4](objects/bookcase/front.png) | [1 × 7](objects/bookcase/side.png) | 4 × 1 | 1 × 4 |
| Кресло для чтения с пледом | [2 × 4](objects/reading_chair/front.png) | [2 × 4](objects/reading_chair/side.png) | 2 × 2 | 2 × 2 |
| Круглый столик с чашкой и книгой | [1 × 2](objects/reading_table/front.png) | [1 × 2](objects/reading_table/side.png) | 1 × 1 | 1 × 1 |
| Стол под защитной тканью | [2 × 4](objects/covered_furniture/front.png) | [2 × 4](objects/covered_furniture/side.png) | 2 × 2 | 2 × 2 |

## Предметы и декор на полу

| Объект | Спереди | Сбоку | Основание спереди | Основание сбоку |
| --- | --- | --- | --- | --- |
| Бордовый ковёр | [5 × 4](floor_objects/wine_rug/front.png) | [4 × 5](floor_objects/wine_rug/side.png) | 5 × 4 | 4 × 5 |
| Синий ковёр | [4 × 4](floor_objects/blue_rug/front.png) | [4 × 4](floor_objects/blue_rug/side.png) | 4 × 4 | 4 × 4 |
| Повреждённые доски с провалом | [3 × 2](floor_objects/damaged_boards/front.png) | [2 × 3](floor_objects/damaged_boards/side.png) | 3 × 2 | 2 × 3 |
| Залатанный участок пола | [3 × 2](floor_objects/repaired_boards/front.png) | [2 × 3](floor_objects/repaired_boards/side.png) | 3 × 2 | 2 × 3 |
| Запасные доски | [2 × 1](floor_objects/spare_planks/front.png) | [1 × 2](floor_objects/spare_planks/side.png) | 2 × 1 | 1 × 2 |
| Свёрнутый ковёр | [2 × 1](floor_objects/rolled_rug/front.png) | [1 × 2](floor_objects/rolled_rug/side.png) | 2 × 1 | 1 × 2 |
