# Калибровка роста wireframe-поворота

Левый профиль 90° задаёт масштаб групповой серии. На холсте 1254 × 1254 px линия пола проходит по `y = 1170`. Высота видимого силуэта измеряется от неё до верхней точки причёски.

| Персонаж | Верх силуэта | Высота силуэта |
| --- | ---: | ---: |
| Альпина | 54 px | 1116 px |
| Мари | 77 px | 1093 px |
| Хоши | 178 px | 992 px |

Анфас 0° дополнительно сверяется по уровням глаз, носа, подбородка, плеч, груди и таза в левом профиле. Оси трёх колонок в анфасе проходят по `x = 303, 627, 951` с шагом 324 px. Стопы стоят на общей линии `y = 1170`.

1. Для каждого исходного PNG укажи линию пола, `y` верхней точки каждой причёски, `x` центра лодыжек и две горизонтальные координаты просветов между фигурами. Числа записаны в порядке Альпина, Мари, Хоши в [файле калибровки](height-calibration.json).
2. Для каждой фигуры вычисли коэффициент как высоту эталонного силуэта, делённую на высоту исходного. Применяй один коэффициент к обеим осям. Совмести стопы с эталонной линией пола и центр лодыжек с его опорной координатой. Если соседние силуэты сближаются, добавь небольшой горизонтальный сдвиг в `offsets`. Текущие сдвиги оставляют минимум 12 px просвета на пересобранных листах по контрольной границе силуэта.
3. Пересобери композицию на общем сером фоне с линией пола. Скрипт пишет кадры в `.chatgpt/`, а левый профиль копирует туда без пересчёта. Команды ниже сохраняют восемь кадров с префиксом `(default)-wireframe-lineup-calibrated-` рядом с GIF. После проверки покажи набор пользователю для утверждения.
4. Собери GIF из восьми PNG в порядке от 0° до 315°. Проверь декодированные кадры, просветы, линию пола, порядок и длительность 500 мс на кадр.

## Повторная сборка

Запускай из корня проекта на macOS со Swift и FFmpeg. После замены исходного листа сначала внеси его новые координаты в файл калибровки.

```sh
set -e
series=Concepts/Characters/Arts
work=.chatgpt/Wireframe-Group-Turnaround
mkdir -p "$work"
calibrated=$(mktemp -d "$work/Calibrated.XXXXXX")
swiftc -O -module-cache-path "$work/Module-Cache" -o "$work/calibrate" Tools/calibrate_wireframe_turnaround.swift
"$work/calibrate" "$series/height-calibration.json" "$series" "$calibrated"
for frame in "$calibrated/"*.png; do
  name=${frame##*/}
  cp "$frame" "$work/(default)-wireframe-lineup-calibrated-${name#*-wireframe-lineup-}"
done
ffmpeg -v error -y -framerate 2 -pattern_type glob \
  -i "$calibrated/(default)-wireframe-lineup-*.png" \
  -filter_complex 'split[art][sample];[sample]palettegen=stats_mode=full:reserve_transparent=0[p];[art][p]paletteuse=dither=bayer:bayer_scale=4' \
  -frames:v 8 -loop 0 -gifflags 0 "$work/(default)-wireframe-lineup-360.gif"
```
