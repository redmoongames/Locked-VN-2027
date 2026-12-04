# Хоши · белый сатиновый комплект

Хоши +15% в нейтральной стойке босиком. На ней белый сатиновый топ на тонких бретелях, трусы со светлой окантовкой и тёмными крестиками и зелёный амулет.

Утверждённые исходники комплекта — чистые ростовые PNG обеих версий, сверенные с 3D в восьми ракурсах. Из них собраны GIF, листы, опорные PNG и портретные кадры. Полные исходные наборы хранятся локально в архиве `.chatgpt/Concepts/`. Для посадки топа и непрерывности бретелей сверяй ракурс без волос. Зелёный камень амулета в парных анфасах, профилях и передних трёхчетвертных ракурсах использует общие цвета.

| Референс | С причёской | Без волос |
| --- | --- | --- |
| Полный рост, восемь ракурсов | [Лист PNG](../Arts/13-hoshi-pixel-full-body-360-8-views.png) | [Лист PNG](../Arts/15-hoshi-pixel-bald-full-body-360-8-views.png) |
| Ростовой поворот с разметкой | [GIF 360°](<../360/(default)-hoshi-pixel-full-body-360.gif>) | [GIF 360°](<../360/(default-bald)-hoshi-pixel-full-body-360.gif>) |
| Ростовой поворот на прозрачном фоне | [GIF 360°](<../360/(default)-hoshi-pixel-full-body-360-transparent.gif>) | [GIF 360°](<../360/(default-bald)-hoshi-pixel-full-body-360-transparent.gif>) |
| Портрет по грудь | [GIF 360°](<../360/(default)-hoshi-pixel-portrait-360.gif>) · [Лист PNG](../Arts/18-hoshi-pixel-portrait-360-8-views.png) | [GIF 360°](<../360/(default-bald)-hoshi-pixel-portrait-360.gif>) · [Лист PNG](../Arts/19-hoshi-pixel-bald-portrait-360-8-views.png) |
| Ростовой лист с Альпиной и Мари | [PNG](<../Arts/(default)-hoshi-pixel-group-sheet.png>) · [GIF](../Arts/09-hoshi-pixel-template-group-turnaround.gif) | [PNG](<../Arts/(default-bald)-hoshi-pixel-group-sheet.png>) · [GIF](../Arts/16-hoshi-pixel-template-group-bald-turnaround.gif) |
| Хоши в трёх позициях | [PNG](../Arts/08-pixel-template-hoshi.png) · [GIF](../360/22-pixel-template-hoshi-turnaround.gif) | [PNG](../Arts/21-pixel-template-hoshi-bald.png) · [GIF](../360/23-pixel-template-hoshi-bald-turnaround.gif) |

[Поворот с палитрой sRGB](<../360/(default-colors)-hoshi-pixel-full-body-360.gif>) объединяет медные волосы и светлый локон в группу «Волосы» слева. Справа группа «Сатин» содержит оттенки топа, трусов, бретелей и окантовки. Для аутлайна во всех ракурсах используется `#200A06`. Оттенки глаз и камня объединены в группу «Радужка и камень амулета». [Свотчи Хоши крупным планом](../Arts/24-hoshi-pixel-color-palette.png)

[Веб-лист с переключателем «Волосы»](../Arts/17-hoshi-pixel-template-group-turnaround.html) вращает Хоши в центре. В [общем просмотрщике поворотов](../../Arts/character-turnaround.html) можно двигать всех трёх персонажей и менять ракурс.

## Опорные PNG

| Серия | Анфас 0° | Левый профиль 90° | Сзади 180° |
| --- | --- | --- | --- |
| Полный рост, с причёской | [PNG](<pixel-000-front.png>) | [PNG](<pixel-090-left-profile.png>) | [PNG](<pixel-180-back.png>) |
| Полный рост, без волос | [PNG](<(default-bald)-hoshi-pixel-full-body-01-front-000.png>) | [PNG](<(default-bald)-hoshi-pixel-full-body-03-left-profile-090.png>) | [PNG](<(default-bald)-hoshi-pixel-full-body-05-back-180.png>) |
| Чистые кадры, с причёской | [0°](<(default)-hoshi-pixel-full-body-clean-01-front-000.png>) | [90°](<(default)-hoshi-pixel-full-body-clean-03-left-profile-090.png>) | [180°](<(default)-hoshi-pixel-full-body-clean-05-back-180.png>) |
| Чистые кадры, без волос | [0°](<(default-bald)-hoshi-pixel-full-body-clean-01-front-000.png>) | [90°](<(default-bald)-hoshi-pixel-full-body-clean-03-left-profile-090.png>) | [180°](<(default-bald)-hoshi-pixel-full-body-clean-05-back-180.png>) |
| Полный рост, с палитрой | [PNG](<palette.png>) | [PNG](<(default-colors)-hoshi-pixel-full-body-03-left-profile-090.png>) | [PNG](<(default-colors)-hoshi-pixel-full-body-05-back-180.png>) |
| Портрет, с причёской | [PNG](<(default)-hoshi-pixel-portrait-01-front-000.png>) | [PNG](<(default)-hoshi-pixel-portrait-03-left-profile-090.png>) | [PNG](<(default)-hoshi-pixel-portrait-05-back-180.png>) |
| Портрет, без волос | [PNG](<(default-bald)-hoshi-pixel-portrait-01-front-000.png>) | [PNG](<(default-bald)-hoshi-pixel-portrait-03-left-profile-090.png>) | [PNG](<(default-bald)-hoshi-pixel-portrait-05-back-180.png>) |

Ростовой холст 960 × 420 px. Игровой кадр 480 × 270 px вырезается из мастер-кадра в масштабе 1:1 и занимает столбцы 240–719 и строки 0–269. Срез проходит на `y = 270`, линия пола — на `y = 402`. В анфасе макушка Хоши с волосами на `y = 60`, поэтому игровая высота составляет 210 px. Портреты 128 × 160 px тоже вырезаны из ростовых кадров в масштабе 1:1.

Во всех поворотах восемь кадров по 180 мс, с шагом 45° от анфаса. Тело, одежда, ось и кадрирование совпадают у обеих версий. Светлый локон остаётся на левой стороне Хоши. Сверка 3D · [Масштаб и кадрирование](../../../../README.md#размеры-персонажей)
