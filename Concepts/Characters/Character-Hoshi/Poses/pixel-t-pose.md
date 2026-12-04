# Хоши · Т-поза в белом сатиновом комплекте

Т-поза собрана на скелете [Хоши +15%](../../Key-References/hoshi-three-d.md). Плечевые суставы, локти и запястья лежат на одной горизонтали, ладони повёрнуты вниз. В обеих моделях один и тот же скелет из 29 суставов и одна геометрия тела. Причёска вынесена в отдельную группу на узле `Head`.

Для анфаса, профилей и вида сзади использованы ортографические проекции 3D-модели. Ракурсы 45°, 135°, 225° и 315° перерисованы в 2D с опорой на [утверждённый пиксельный поворот](../../Key-References/hoshi-default.md). Голова, причёска и нижняя часть ног перенесены из утверждённых кадров.

| Материал | С причёской | Без волос |
| --- | --- | --- |
| Прозрачный поворот 360° | [GIF](<(default)-pixel-full-body-t-pose-360-transparent.gif>) | [GIF](<(default-bald)-pixel-full-body-t-pose-360-transparent.gif>) |
| Чистые мастер-кадры | [8 PNG](pixel-t-pose-with-hair-clean-frames-index.md) | [8 PNG](pixel-t-pose-without-hair-clean-frames-index.md) |
| Опорные PNG | [Анфас](pixel-t-pose-with-hair-clean-frames-01-front-000.png) · [Профиль](pixel-t-pose-with-hair-clean-frames-03-left-profile-090.png) · [Сзади](pixel-t-pose-with-hair-clean-frames-05-back-180.png) | [Анфас](pixel-t-pose-without-hair-clean-frames-01-front-000.png) · [Профиль](pixel-t-pose-without-hair-clean-frames-03-left-profile-090.png) · [Сзади](pixel-t-pose-without-hair-clean-frames-05-back-180.png) |

Ортографическая камера фиксирует ось на `x = 480` и пол на `y = 402` на холсте 960 × 420 px. В анфасе макушка с причёской находится на `y = 60`. Игровой кроп 480 × 270 px берётся из столбцов 240–719 и строк 0–269 в масштабе 1:1. У мастеров бинарная прозрачность. Оба GIF используют общую палитру sRGB и зацикливаются от анфаса по восьми ракурсам с шагом 45° и выдержкой 180 мс.
