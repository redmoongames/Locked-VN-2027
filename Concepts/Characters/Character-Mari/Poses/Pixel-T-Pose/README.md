# Мари · Т-поза в белом сатине

Модель собрана на основе действующей пиксельной 3D-модели и пропорций [подтянутой Мари, вариант 02](../../Pixel-Art/Body-Build-Turnarounds/README.md). Плечи, локти и запястья лежат на одной горизонтали, ладони повёрнуты вниз. Обе версии используют один скелет из 29 суставов и общую геометрию тела. Причёска крепится отдельной группой к узлу `Head`. В каждом GLB есть анимация полного оборота.

| Материал | С волосами | Без волос |
| --- | --- | --- |
| 3D-модель | [GLB](<../../References/Three-D/T-Pose/(default)-mari-t-pose.glb>) | [GLB](<../../References/Three-D/T-Pose/(default-bald)-mari-t-pose.glb>) |
| Пиксельный поворот 360° | [Прозрачный GIF](<With-Hair/(default)-pixel-full-body-t-pose-360-transparent.gif>) | [Прозрачный GIF](<Without-Hair/(default-bald)-pixel-full-body-t-pose-360-transparent.gif>) |
| Мастер-кадры RGBA | [8 PNG](With-Hair/Clean-Frames/) | [8 PNG](Without-Hair/Clean-Frames/) |
| Опорные PNG | [Анфас](With-Hair/Clean-Frames/01-front-000.png) · [Профиль](With-Hair/Clean-Frames/03-left-profile-090.png) · [Со спины](With-Hair/Clean-Frames/05-back-180.png) | [Анфас](Without-Hair/Clean-Frames/01-front-000.png) · [Профиль](Without-Hair/Clean-Frames/03-left-profile-090.png) · [Со спины](Without-Hair/Clean-Frames/05-back-180.png) |

Пиксельные кадры сгенерированы встроенным ImageGen по ортографическим проекциям. В финальном экспорте кадры приведены к единому масштабу, длина рук в проекции сверена с 3D, края очищены до бинарной прозрачности, а сатин приведён к палитре белого комплекта. [Промпты ImageGen](imagegen-prompts.md)

У всех пиксельных кадров холст 960 × 420 px, общая ось вращения `x = 480` и линия пола `y = 402`. В GIF восемь ракурсов с шагом 45° и выдержкой 180 мс. Поворот зациклен от анфаса.
