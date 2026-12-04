# Мари · Т-поза в белом сатине

Т-поза сохраняет пропорции [подтянутой Мари, вариант 02](body-build-turnarounds.md). Плечи, локти и запястья лежат на одной горизонтали, ладони повёрнуты вниз. Обе версии используют один скелет из 29 суставов и общую геометрию тела.

| Материал | С волосами | Без волос |
| --- | --- | --- |
| Пиксельный поворот 360° | [Прозрачный GIF](<../360/(default)-pixel-full-body-t-pose-360-transparent.gif>) | [Прозрачный GIF](<../360/(default-bald)-pixel-full-body-t-pose-360-transparent.gif>) |
| Мастер-кадры RGBA | [8 PNG](pixel-t-pose-with-hair-clean-frames-index.md) | [8 PNG](pixel-t-pose-without-hair-clean-frames-index.md) |
| Опорные PNG | [Анфас](pixel-t-pose-with-hair-clean-frames-01-front-000.png) · [Профиль](pixel-t-pose-with-hair-clean-frames-03-left-profile-090.png) · [Со спины](pixel-t-pose-with-hair-clean-frames-05-back-180.png) | [Анфас](pixel-t-pose-without-hair-clean-frames-01-front-000.png) · [Профиль](pixel-t-pose-without-hair-clean-frames-03-left-profile-090.png) · [Со спины](pixel-t-pose-without-hair-clean-frames-05-back-180.png) |

Пиксельные кадры сгенерированы встроенным ImageGen по ортографическим проекциям. В финальном экспорте кадры приведены к единому масштабу, длина рук в проекции сверена с 3D, края очищены до бинарной прозрачности, а сатин приведён к палитре белого комплекта. [Промпты ImageGen](pixel-t-pose-imagegen-prompts.md)

У всех пиксельных кадров холст 960 × 420 px, общая ось вращения `x = 480` и линия пола `y = 402`. В GIF восемь ракурсов с шагом 45° и выдержкой 180 мс. Поворот зациклен от анфаса.
