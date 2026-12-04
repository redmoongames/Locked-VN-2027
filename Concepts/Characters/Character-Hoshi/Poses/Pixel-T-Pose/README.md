# Хоши · Т-поза в белом сатиновом комплекте

Т-поза собрана на скелете [Хоши +15%](../../References/Three-D/README.md). Плечевые суставы, локти и запястья лежат на одной горизонтали, ладони повёрнуты вниз. В обеих моделях один и тот же скелет из 29 суставов и одна геометрия тела. Причёска вынесена в отдельную группу на узле `Head`.

Для анфаса, профилей и вида сзади использованы ортографические проекции 3D-модели. Ракурсы 45°, 135°, 225° и 315° перерисованы в 2D с опорой на [утверждённый пиксельный поворот](../../References/Outfits/Default/README.md). Голова, причёска и нижняя часть ног перенесены из утверждённых кадров.

| Материал | С причёской | Без волос |
| --- | --- | --- |
| 3D-модель | [GLB](<../../References/Three-D/T-Pose/(default)-hoshi-t-pose.glb>) | [GLB](<../../References/Three-D/T-Pose/(default-bald)-hoshi-t-pose.glb>) |
| Прозрачный поворот 360° | [GIF](<With-Hair/(default)-pixel-full-body-t-pose-360-transparent.gif>) | [GIF](<Without-Hair/(default-bald)-pixel-full-body-t-pose-360-transparent.gif>) |
| Чистые мастер-кадры | [8 PNG](With-Hair/Clean-Frames/) | [8 PNG](Without-Hair/Clean-Frames/) |
| Опорные PNG | [Анфас](With-Hair/Clean-Frames/01-front-000.png) · [Профиль](With-Hair/Clean-Frames/03-left-profile-090.png) · [Сзади](With-Hair/Clean-Frames/05-back-180.png) | [Анфас](Without-Hair/Clean-Frames/01-front-000.png) · [Профиль](Without-Hair/Clean-Frames/03-left-profile-090.png) · [Сзади](Without-Hair/Clean-Frames/05-back-180.png) |

Ортографическая камера фиксирует ось на `x = 480` и пол на `y = 402` на холсте 960 × 420 px. В анфасе макушка с причёской находится на `y = 60`. Игровой кроп 480 × 270 px берётся из столбцов 240–719 и строк 0–269 в масштабе 1:1. У мастеров бинарная прозрачность. Оба GIF используют общую палитру sRGB и зацикливаются от анфаса по восьми ракурсам с шагом 45° и выдержкой 180 мс.
