# Как генерировать позы Хоши

Шаблон ImageGen собран по [серии из 20 поз в белом комплекте](Anime/Pose-Sheets/hoshi-white-set-action-poses-a4.pdf). Описание одежды в шаблоне соответствует актуальному референсу. Действие, положение камеры, поворот головы и эмоция задаются отдельно для каждой позы.

## Референсы

1. **Основной лист в полный рост.** Пропорции, силуэт и крой белого сатинового комплекта. [Хоши в пяти ракурсах](../Anime-Style/Reference-Sheets/01-anime-full-body-5-views.png)
2. **Основной лист по грудь.** Черты лица, открытый разрез глаз, крупные пряди, белый локон, амулет и посадка топа. [Хоши в трёх ракурсах](../Anime-Style/Reference-Sheets/02-anime-portrait-3-views.png)
3. **Светотень.** Форма теней и бликов на коже. Базовый тон бери из общей палитры героинь. [Жест «стой»](Anime/White-Set-Poses/11-halt.png) · [Тона кожи](../../Key-References/Skin-Palettes/README.md#тона-кожи-героинь)

Для пиксельных спрайтов бери соответствующий угол из чистых кадров утверждённого поворота +15%. Посадку тонких непрозрачных бретелей и форму головы сверяй по варианту без волос. [Комплект референсов](../References/Outfits/Default/README.md) · [Сверка тела с 3D](../References/Three-D/Hoshi-Body-Fit.png)

## Стиль и покрас

Цифровая 2D-аниме иллюстрация с мягким цел-шейдингом. Тонкий тёпло-коричневый контур и крупные цветовые массы сохраняют читаемость силуэта. Мягкие переходы внутри этих масс дают объём, а чёткие края контактных теней помогают разделить перекрывающиеся формы.

- **Контур.** Силуэт немного плотнее внутренних линий. Усиливай штрих в местах перекрытия и на теневой стороне. На освещённых краях, лице и мелких деталях оставляй более тонкую линию.
- **Свет и кожа.** Один широкий тёплый источник сверху слева. У Хоши самый светлый тон кожи среди героинь. Основа — бледная розово-персиковая, свет — кремово-розовый, тени — приглушённые тёпло-розовые. На освещённых плоскостях бёдер и голеней клади широкие блики. На коленях и гребнях голеней добавляй небольшие световые акценты. Под коленом и там, где конечности перекрываются, тень темнее и чётче. По округлой форме тень растворяется в полутоне. Живот сохраняет мягкий переход тона без прорисованного пресса. [Приземление с опорой на руку](Anime/White-Set-Action-Poses/03-three-point-landing.png)
- **Волосы.** Собирай волосы из крупных медных прядей с базовым тоном `#EB5E32`. Для каждой пряди достаточно широкого пятна света и общей массы красно-коричневой тени. Белый локон — отдельная прядь цвета слоновой кости с мягкой тёплой тенью по сгибу. Его видимость зависит от ракурса. [Палитра Хоши](../References/Outfits/Default/Colors/24-pixel-color-palette.png)
- **Лицо и глаза.** Границы света на лице мягче, чем на одежде. В нейтральной мимике верхнее веко открыто, брови расслаблены. В видимых глазах используй тёмный верх радужки, более светлый зелёный низ и один небольшой блик.
- **Белый сатин.** Кремово-белая основа и прохладные серо-серебристые тени. Блики на ткани уже и ярче кожных, они повторяют направление складок и натяжение ткани. У топа тонкие бретели и гладкая окантовка. По центральному шву трусов спереди и сзади идёт тёмная декоративная строчка крестиками поверх непрозрачной ткани. [Актуальный комплект](../Anime-Style/Reference-Sheets/01-anime-full-body-5-views.png)

### Блок покраса для ImageGen

```text
Render in polished 2D anime illustration style with fine warm brown linework, clear silhouettes and softly blended cel shading. Use one broad warm key light from the upper left. Give Hoshi a very fair pink-peach complexion, with #FEC9BA as the neutral base, #FFD9CE for the cream-pink light and #DE9A87 for muted warm shadows. Build broad highlights along the lit thighs and shins, with small soft accents on the knees. Give overlap shadows crisp edges and blend shadow into half-tone across rounded forms. Keep the abdomen softly lit and relaxed, with no visible abdominal muscle definition. Group the bright copper-orange hair around #EB5E32 into large locks with one broad highlight and a cohesive auburn shadow per lock. Paint the ivory forelock as one distinct lock. For white satin, use cool silver-gray fold shadows and narrower, brighter highlights that follow the fabric folds and tension. Keep facial shading soft and let the expression match the action.
```

## Промпт для одной позы

Прикрепи три референса в указанном порядке. В `{ACTION_AND_VIEW}` опиши действие, опору, положение рук и ног, ракурс камеры, направление головы и эмоцию. В `{FRAMING}` подставь `portrait`, `square` или `landscape` по форме силуэта.

```text
Create one high-quality full-body concept pose of Hoshi, an adult fictional character in a narrative adventure game. Image 1 is the primary full-body reference for her design, proportions and outfit. Image 2 is the primary chest-up reference for her face, hair, pendant and camisole fit. Image 3 is the skin rendering and lighting reference.

Preserve Hoshi's recognizable facial structure, short shaggy copper-orange hair in broad locks, single ivory-white forelock on her left, rounded open green eyes where visible, and green oval pendant on a thin cord where visible. Use an opaque white satin bralette with thin straps, a softly rounded neckline and smooth binding, and matching white satin briefs with flat edging. Add dark decorative X stitches over solid fabric along the center seam of the briefs, visible in the front or back according to the angle. She is barefoot. Keep her small bust and softly rounded, relaxed abdomen with a subtle navel and no visible abdominal muscle definition.

Use polished anime linework and softly blended cel shading. Light her with a warm directional key from the upper left. Give Hoshi a very fair pink-peach complexion with a neutral base of #FEC9BA. Paint broad cream-pink highlights on the lit thighs and shins, small soft highlights at the knees, and muted warm shadows on far planes, calves and overlaps. Use quieter skin shading on the arms and face, and gentle diffuse shading across the abdomen. Show the satin through soft folds and restrained silver-white highlights.

Pose and camera. {ACTION_AND_VIEW}
Choose the head angle, gaze and facial expression that sell the action. The face may be seen from the front, in three-quarter view, in profile, or be hidden entirely in a rear view. Match the visibility of the forelock and amulet to the angle.

Use {FRAMING} framing and a neutral, nonsexual presentation. Draw exactly one complete figure with a readable silhouette and clear separation between the limbs. Leave comfortable margins around the hair, fingers and bare feet. Deliver one PNG with genuine transparent alpha, no background, floor line, external cast shadow, text or effects.
```

## Как задавать ракурс и мимику

- **Сначала действие.** Назови один момент движения. Уточни, где опора, куда перенесён вес, что делают руки и где остаётся просвет между конечностями. Для новой позы меняй линию движения, опору и жест, чтобы силуэты отличались даже в миниатюре.
- **Раздельно задавай камеру, корпус и голову.** Камера может видеть фигуру со спины, пока Хоши смотрит вниз или поворачивает голову в профиль. Если нужный ракурс скрывает лицо, действие передают наклон головы, разворот плеч и жест. [Поправляет волосы со спины](Anime/White-Set-Action-Poses/11-gather-hair.png)
- **Подбирай выражение к действию.** Прямой взгляд подходит для жеста «тише», при осмотре локтя взгляд уходит вниз, а сонный зевок читается по полуприкрытым глазам и расслабленным плечам. Узнаваемость держится на чертах лица, причёске и пропорциях. [Осматривает локоть в профиль](Anime/White-Set-Action-Poses/12-check-elbow.png), [зевает анфас](Anime/White-Set-Action-Poses/13-sleepy-yawn.png), [просит тишины](Anime/White-Set-Action-Poses/20-quiet.png)

### Примеры для `{ACTION_AND_VIEW}`

- **Анфас.** `Front view, a sleepy restrained yawn with one loose fist over the mouth and the other hand rubbing one eye. Soften her eyelids and keep her shoulders relaxed. Her weight rests on one leg.`
- **Профиль.** `True profile, carefully inspecting the point of her own bent elbow while the opposite hand supports the forearm. Her shoulders tip forward and her eyes look down with quiet concentration.`
- **Со спины.** `True rear view, both hands gathering the short hair at the nape, elbows raised and clearly separated. Shift her weight onto one foot with the other toe resting behind. Only the back of her head is visible.`

## Проверка готовой позы

- В маленьком превью читаются жест, опора и направление движения. В полном размере проверь кисти, стопы, края волос и костюма.
- Проверь, что на ногах видны и тёплые блики, и более глубокие тени. Живот сохраняет мягкую светотень без рельефа пресса.
- Открывай PNG на светлом и тёмном фоне, чтобы проверить прозрачность и контур. Храни каждую позу отдельным PNG. Для сравнения серии собери обзорный лист из уже готовых кадров.
