# Хоши · прозрачный аниме-поворот

| Вариант | GIF 360° | Мастер-кадры PNG | Ростовой лист |
| --- | --- | --- | --- |
| С причёской | [GIF](<../360/(default)-hoshi-anime-full-body-360-transparent.gif>) | [8 PNG](hoshi-reference-sheets-proportion-turnaround-with-hair-frames-index.md) | [Лист](<(default)-hoshi-anime-full-body-360-reference-sheet.png>) |
| Без волос | [GIF](<../360/(default-bald)-hoshi-anime-full-body-360-transparent.gif>) | [8 PNG](hoshi-reference-sheets-proportion-turnaround-without-hair-frames-index.md) | [Лист](<(default-bald)-hoshi-anime-full-body-360-reference-sheet.png>) |

Каждый ракурс сгенерирован отдельным вызовом встроенного ImageGen по соответствующему аниме-кадру Хоши. Грудь, крой топа, бретели и детали комплекта сверены с ростовым эталоном. Анимации зациклены, восемь кадров по 180 мс в порядке `0°, 45°, 90°, 135°, 180°, 225°, 270°, 315°`.

PNG и GIF имеют размер 640 × 1440 px. Холст соответствует области `x = 400–559` и `y = 48–407` [пиксельного эталона](../Costume-Default/README.md) в масштабе 4:1. Ось поворота находится на `x = 320`, линия пола — на `y = 1416`. Каждый рисунок масштабирован пропорционально и размещён относительно этих ориентиров. Прозрачность взята из исходных аниме-рисунков. После декодирования GIF прозрачность всех восьми кадров совпадает с мастер-кадрами PNG.

Ростовые листы 3840 × 1680 px собраны из тех же мастер-кадров и используют одну линию пола.

## Палитра кожи

Светлый розово-персиковый. Обе версии используют три опорных оттенка sRGB из [палитры Хоши](../../../../Assets/Visual-Novel/characters/hoshi/PALETTE.md). В рисунках сохранены плавные переходы между оттенками.

| Роль | Название | HEX |
| --- | --- | --- |
| Тень | Приглушённый розово-персиковый | `#DE9A87` |
| База | Светлый розово-персиковый | `#FEC9BA` |
| Свет | Кремово-розовый | `#FFD9CE` |

## Промпт генерации

В каждом вызове указан ровно один ракурс и приложен один исходный ростовой кадр. Местоимения «левый» и «правый» в названиях профилей описывают направление поворота в кадре. Светлый локон остаётся слева у Хоши.

```text
Generate ONE independent, production-quality finished hand-drawn 2D anime character frame of Hoshi, a visibly adult fictional game character. Highest native resolution and quality. Vertical 2:3 portrait format. Image 1 is the exact previous geometry for THIS single angle; match its proportions, head/eye/shoulder/waist/hip/knee/ankle levels, camera and placement of hands/feet, but redraw the art cleanly with crisp continuous contours, clear fingertips and clean fabric seams.

Camera and pose: [one explicit angle]. One neutral orthographic standing pose, uncropped from crown to toes, bare feet, relaxed hands. No perspective foreshortening. Fill about 90% of height with safe equal top/bottom margins.

Same character and clothes as image 1: the same small, modest chest with shallow side projection, opaque silver-white satin cropped top with the exact existing neckline and thin straps, matching opaque satin bottoms with plain edge piping and dark central cross stitches, thin dark necklace and green oval pendant where visible, pale pink-peach skin, green eyes where visible. Do not redesign any clothes.

[With hair] Copper shag haircut and ONE ivory forelock on Hoshi’s anatomical left, match exactly the side visibility of the reference.
[Without hair] Completely bare scalp, natural scalp/ears/nape matching the reference, no hair or stubble, natural brows.

Use clean fine dark warm-brown anime ink, consistent controlled warm daylight, simple satin highlights, clear cel shadows, stable palette and fine high-quality rendering. For animation, use plain truly transparent background with an actual alpha channel, binary clear silhouette edges in empty gaps, no shadow or glow outside the silhouette, no floor, guides, text, gradients outside the figure, repeated figures, or panel layout.
```

Промпт для задних ракурсов 180° и 225° с причёской уточняет видимость светлого локона.

> In this specific rear angle, Hoshi's single ivory forelock is hidden behind the copper hair and head. All visible hair is orange copper and warm copper shadow with normal copper highlights; absolutely no pale ivory or white side strands or cream locks anywhere in the visible rear hair.
