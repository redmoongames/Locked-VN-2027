# Общие wireframe-листы

Для сверки размеров используй [ключевые размеры](Key-References.md#ключевые-размеры). Референсы 3D-wireframe — растровые иллюстрации с нарисованными линиями сетки по поверхности и серой матовой светотенью.

[Групповой ростовой поворот Альпины, Мари и Хоши](wireframe-full-body-turnaround.md) с прямым каре Альпины, высоким волнистым хвостом Мари и тонкими голенями Хоши.

[Анфас и левый профиль с общей разметкой](wireframe-front-profile-alignment.md) на холстах 1280 × 1280 px. Оба ракурса с волосами и без, с обновлённым лицом и формой головы Хоши.

[Пять групповых анфасов с более узкими бёдрами Хоши и исходный левый профиль](wireframe-hoshi-slimmer-thighs.md).

Альпина слева, Мари в центре, Хоши справа. Все три листа собраны на квадратных холстах 1024 × 1024 px. Масштаб фигур задан по пиксельным кадрам каждого ракурса в соотношении 2,5:1. Стопы опираются на общую линию пола.

У Альпины узкий разрез глаз, у Мари среднее раскрытие, у Хоши самое широкое. У Хоши слоистое каре с центральным пробором, концами наружу и светлой прядью на её левой стороне.

На этих листах у Хоши немного увеличены глаза, уменьшен объём груди и слегка уменьшена выпуклость ягодиц в боковых ракурсах.

- [Анфас, 0°](<(default)-wireframe-lineup-initial-000-front.png>)
- [Левый профиль, 90°](<(default)-wireframe-lineup-initial-090-left-profile.png>)
- [Спереди в три четверти, 45°](<(default)-wireframe-lineup-initial-045-front-three-quarter.png>)

[Обновлённый групповой профиль, 90°](<(default)-wireframe-lineup-090-alpina-03c.png>) на холсте 1254 × 1254 px. Слева Альпина с силуэтом 03C, в центре Мари с вариантом объёма ягодиц 03, справа Хоши.

Те же изображения Хоши собраны на [отдельном ростовом листе](<../Character-Hoshi/References/(default)-hoshi-wireframe-000-045-090.png>).

[Лист с направляющими и замерами глаз](<(default)-wireframe-eye-guides.png>) показывает раскрытие по центру радужки Хоши и ширину глаз Альпины и Мари в анфас. Раскрытие Хоши в передних ракурсах сведено к 20 px по профильному образцу.

[Пиксельный лист для сверки пропорций](<../Character-Mari/References/(default)-mari-pixel-group-sheet.png>) · [Эталон серого wireframe-рендера](<../Character-Hoshi/References/(default)-hoshi-wireframe-90-135-180.png>)

## Групповые листы по пояс с причёсками Мари

Два набора по три кадра, 896 × 462 px. Альпина слева, Мари в центре, Хоши справа. Мари взята из [сценических листов 08 и 09](../Character-Mari/Studies/hair-variations.md#сценические-укладки) и подогнана по масштабу к групповым кадрам.

| Причёска Мари | 0° | 90° | 45° |
| --- | --- | --- | --- |
| Высокий волнистый хвост | [Анфас](<(default)-wireframe-lineup-mari-09-high-wavy-ponytail-000-front.png>) | [Левый профиль](<(default)-wireframe-lineup-mari-09-high-wavy-ponytail-090-left-profile.png>) | [Спереди в три четверти](<(default)-wireframe-lineup-mari-09-high-wavy-ponytail-045-front-three-quarter.png>) |
| Полусобранные волны | [Анфас](<(default)-wireframe-lineup-mari-08-half-up-cascade-000-front.png>) | [Левый профиль](<(default)-wireframe-lineup-mari-08-half-up-cascade-090-left-profile.png>) | [Спереди в три четверти](<(default)-wireframe-lineup-mari-08-half-up-cascade-045-front-three-quarter.png>) |

<details>
<summary>Промпты ImageGen</summary>

Анфас

```text
Use case: stylized-concept character lineup. Create ONE finished shaded 3D-model wireframe drawing of three adult fictional game characters, all in the SAME view: 0° strict straight-on front orthographic view: noses, sternums, both knees, and toes face the camera. Left and right shoulders are seen equally. Preserve the visible front costume seams, little dark decorative X-stitches, and Hoshi's oval pendant.
Input 1 is the exact character-design, floor, target viewpoint and relative silhouette blueprint for THIS sheet. Read each silhouette separately left to right. Input 2, the original pixel group sheet, confirms relative heights, figure order and identity. Input 3, the Hoshi wireframe sheet, is the finish reference ONLY: light matte gray clay, subtle visible cool-gray lines indicating clean quadrilateral surface topology, soft studio lighting, gently shaded volume. Ignore the Hoshi sheet's repeated single character and its three different views.
Draw exactly three full-body distinct women from left to right: Alpina (tallest; short rounded chestnut bob in grayscale, broad left-ear silver cuff, fuller soft build), Mari (middle height; long pale sweeping waves, pearl ear stud, moderately athletic build), Hoshi (shortest and narrower; short cinnamon-curled bob in grayscale, projecting swept tuft, distinctive very pale lock on her left side, oval pendant). Forelock and cut of clothing should match the reference where visible. All three wear their opaque light-colored satin thin-strap top and matching briefs with neat bound edges. Barefoot, neutral upright stance, hands naturally on either side. Keep visual ratio between the upper body and legs as drawn in input 1. Preserve exact relatives: Alpina roughly 3.5% taller than Mari and 9% taller than Hoshi, Hoshi distinctly more petite. Same ground height under all feet; stature difference is above the baseline. Use coherent fine quad loops over each visible surface including hands, feet, face, cloth and sculpted hair; gray monochrome with modest tonal separation of materials. Keep the hair carefully on-model. Clean technical character-reference presentation, no sexualized posing or exaggerated proportions.
Landscape, three non-overlapping equally spaced figures, full crown-to-sole silhouettes with light breathing room above the tallest head and below feet. Make each figure as large as practical for high-resolution detail; preserve relative heights and demeanor. TRUE TRANSPARENT background throughout the gaps and around the three silhouettes. No floor marks, shadow blobs, labels, captions, decorative graphics, pixel stair-stepping or graphics from the reference sheet. Highest available quality.
```

Левый профиль

```text
Use case: stylized-concept character lineup. Create ONE finished shaded 3D-model wireframe drawing of three adult fictional game characters, all in the SAME view: 90° strict left-facing side orthographic view: all noses, sternums, knees, toes point directly left, far shoulders and limbs naturally occluded; exactly one eye visible per character. No head twist. Keep enough separation that all three silhouettes have clear space.
Input 1 is the exact character-design, floor, target viewpoint and relative silhouette blueprint for THIS sheet. Read each silhouette separately left to right. Input 2, the original pixel group sheet, confirms relative heights, figure order and identity. Input 3, the Hoshi wireframe sheet, is the finish reference ONLY: light matte gray clay, subtle visible cool-gray lines indicating clean quadrilateral surface topology, soft studio lighting, gently shaded volume. Ignore the Hoshi sheet's repeated single character and its three different views.
Draw exactly three full-body distinct women from left to right: Alpina (tallest; short rounded chestnut bob in grayscale, broad left-ear silver cuff, fuller soft build), Mari (middle height; long pale sweeping waves, pearl ear stud, moderately athletic build), Hoshi (shortest and narrower; short cinnamon-curled bob in grayscale, projecting swept tuft, distinctive very pale lock on her left side, oval pendant). Forelock and cut of clothing should match the reference where visible. All three wear their opaque light-colored satin thin-strap top and matching briefs with neat bound edges. Barefoot, neutral upright stance, hands naturally on either side. Keep visual ratio between the upper body and legs as drawn in input 1. Preserve exact relatives: Alpina roughly 3.5% taller than Mari and 9% taller than Hoshi, Hoshi distinctly more petite. Same ground height under all feet; stature difference is above the baseline. Use coherent fine quad loops over each visible surface including hands, feet, face, cloth and sculpted hair; gray monochrome with modest tonal separation of materials. Keep the hair carefully on-model. Clean technical character-reference presentation, no sexualized posing or exaggerated proportions.
Landscape, three non-overlapping equally spaced figures, full crown-to-sole silhouettes with light breathing room above the tallest head and below feet. Make each figure as large as practical for high-resolution detail; preserve relative heights and demeanor. TRUE TRANSPARENT background throughout the gaps and around the three silhouettes. No floor marks, shadow blobs, labels, captions, decorative graphics, pixel stair-stepping or graphics from the reference sheet. Highest available quality.
```

Спереди в три четверти

```text
Use case: stylized-concept character lineup. Create ONE finished shaded 3D-model wireframe drawing of three adult fictional game characters, all in the SAME view: 45° FRONT left three-quarter orthographic view: all noses and toes point diagonally towards screen left, both eyes visible with the far eye foreshortened, front of chest and garment visible with the near side. The head, ribcage, hips and feet rotate together. Match the direction and turn in reference 1.
Input 1 is the exact character-design, floor, target viewpoint and relative silhouette blueprint for THIS sheet. Read each silhouette separately left to right. Input 2, the original pixel group sheet, confirms relative heights, figure order and identity. Input 3, the Hoshi wireframe sheet, is the finish reference ONLY: light matte gray clay, subtle visible cool-gray lines indicating clean quadrilateral surface topology, soft studio lighting, gently shaded volume. Ignore the Hoshi sheet's repeated single character and its three different views.
Draw exactly three full-body distinct women from left to right: Alpina (tallest; short rounded chestnut bob in grayscale, broad left-ear silver cuff, fuller soft build), Mari (middle height; long pale sweeping waves, pearl ear stud, moderately athletic build), Hoshi (shortest and narrower; short cinnamon-curled bob in grayscale, projecting swept tuft, distinctive very pale lock on her left side, oval pendant). Forelock and cut of clothing should match the reference where visible. All three wear their opaque light-colored satin thin-strap top and matching briefs with neat bound edges. Barefoot, neutral upright stance, hands naturally on either side. Keep visual ratio between the upper body and legs as drawn in input 1. Preserve exact relatives: Alpina roughly 3.5% taller than Mari and 9% taller than Hoshi, Hoshi distinctly more petite. Same ground height under all feet; stature difference is above the baseline. Use coherent fine quad loops over each visible surface including hands, feet, face, cloth and sculpted hair; gray monochrome with modest tonal separation of materials. Keep the hair carefully on-model. Clean technical character-reference presentation, no sexualized posing or exaggerated proportions.
Landscape, three non-overlapping equally spaced figures, full crown-to-sole silhouettes with light breathing room above the tallest head and below feet. Make each figure as large as practical for high-resolution detail; preserve relative heights and demeanor. TRUE TRANSPARENT background throughout the gaps and around the three silhouettes. No floor marks, shadow blobs, labels, captions, decorative graphics, pixel stair-stepping or graphics from the reference sheet. Highest available quality.
```

Детали в профиль

```text
Use case: precise-object-edit. Make a tiny local accessory correction to image 1, a transparent full-body gray clay quad-wireframe lineup of three adult fictional characters. Add Alpina's wide polished silver cuff wrapping the upper outside rim of her visible ear, following the design in image 2. On Hoshi at the far right, restore her fine necklace cord and small oval pendant where they are visible on the front contour just above her shirt, as in image 3. Keep both details rendered in grayscale with restrained lighter metallic values. Input 1 determines all composition, current poses, exact character identities, proportions, line density, shading, outfits, positions, and transparent backdrop. Inputs 2 and 3 refer to accessory designs only. Preserve the distinct gray shades, all three full uncropped silhouettes, camera direction, shared floor height, alpha transparency and landscape dimensions of input 1. Preserve all anatomy and figure silhouettes. Do not change other details or add text, base or shadows. Output highest quality with genuine clean background transparency.
```

Детали в три четверти

```text
Use case: precise-object-edit. Make a tiny local accessory correction to image 1, a transparent full-body gray clay quad-wireframe lineup of three adult fictional characters. On Alpina (left figure), add her recognizable wide polished silver cuff wrapping the upper outside rim of her visible ear, following the design in image 2. The ear detail should be a broad ear cuff on the top outer ear, not a pearl stud. Mari keeps her own pearl stud, and Hoshi keeps her own necklace. Input 1 determines all composition, current poses, exact character identities, proportions, line density, shading, outfits, positions, and transparent backdrop. Inputs 2 and 3 refer to accessory designs only. Preserve the distinct gray shades, all three full uncropped silhouettes, camera direction, shared floor height, alpha transparency and landscape dimensions of input 1. Preserve all anatomy and figure silhouettes. Do not change other details or add text, base or shadows. Output highest quality with genuine clean background transparency.
```

</details>

<details>
<summary>Промпты ImageGen для правки глаз и причёски</summary>

Анфас

```text
Use case: precise-object-edit. Edit image 1, a wide horizontal grayscale clay wireframe head lineup with three adult characters. Return the same crop and framing, including every head and the small area of the shoulders already visible in the reference. Make a precise small in-place lid-shape edit for each face and replace the third character's hair. Keep all faces exactly front-facing, with equivalent gaze, head position, chin, nose, mouth, and existing calm neutral expression. Keep the image background, relative facial sizes and horizontal placement as in image 1. 
Left, Alpina with bob and silver ear cuff: make the eyelid openings visibly narrow and elongated. Lower upper eyelids to cover more iris, maintain natural almond shape and neutral brows. Center, Mari with long waves: mid-openness, directly between Alpina and Hoshi in vertical lid aperture relative to width, with a soft almond shape. Right, Hoshi: most open, higher upper lids and a wider vertical iris exposure, natural relaxed brows. The three eye openings must read distinctly as narrow, medium, and open in that order.
On Hoshi alone transfer the entire hairstyle from the head shown in image 2. It has a smooth low crown split at the center, three broad smoothly tapered layers flipping away from the face on both sides, and the light shade on one solid lock on the viewer's right along her temple. Remove old crown tuft and rounded ringlets. Overlay fine curved quad topology on the new hairstyle as in reference. Maintain the pose, head scale, eye height, neck, and existing tonal values of all heads. Do not edit the long hair of the center character or the bob of the first. Same monochrome finished gray matte model texture and even beige-gray background. No labels, borders, graphics, or additional figures. Highest available quality.
```

Левый профиль

```text
Use case: precise-object-edit. Edit input 1, a square 1024 × 1024 monochrome gray clay wireframe illustration of three adult fictional women. Return the same complete image at the same square dimensions and composition. Required camera angle: strict left profile, changing the one visible eye for each woman and preserving nose locations, the jaw silhouette, and gaze direction. Only two regions receive intentional changes: eye openings on each face, and Hoshi's entire hairstyle on the right.

EYES: Show a clearly readable graduated difference in vertical eyelid opening while preserving each woman's existing neutral closed-mouth expression, overall head proportions, eye-corner spacing, eyebrow shape, pupil direction, and exposure.
• Left figure Alpina: visibly the narrowest and most horizontally elongated eyes. Lower the upper eyelid through the top part of her iris and use long gently upturned almond contours and a low lid arc. Maintain steady neutral eye contact without a squint or scowl. Input 3 is Alpina's eyelid shape reference only.
• Center figure Mari: eyes of clearly intermediate opening, quantitatively near the midpoint between Alpina and Hoshi in visible eye height relative to width. Keep a calm soft almond shape, an upper lid with medium curvature, and moderate iris exposure. Input 4 is Mari's eyelid shape reference only.
• Right figure Hoshi: clearly the most open and rounder almond eyes, with a higher upper lid and more visible iris, as on her new hairstyle reference. Keep a calm natural expression and adult character proportions, no surprised eyebrows or huge pupils. The ordering in height-to-width aperture from smallest to largest must be unmistakable: Alpina < Mari < Hoshi.

HAIR: Only on Hoshi, replace her old curled bob entirely with the hairstyle seen on the first 90° figure in input 2. This is a low, smooth parted crown with a defined near-center split and broad face-framing wings, layered mid-length bob ending around neck level, three broad tapered layers that flip distinctly outward on the sides and back, and one wide solid pale ivory lock on her anatomical left sweeping from the part along the temple to ear level. Follow the new reference silhouette and directly match its lock grouping and direction. Her previous high projecting curl and rounded ringlets are completely absent. In this edit use input 2 for Hoshi's hair only, with the same cool thin quad-wireframe lines flowing across its surfaces. Hoshi's existing face identity, chin position, neck, cord, and oval pendant stay in place.

Lock the canvas, flat warm gray background, floor line, relative figure size, original stance and spacing, body and head positions, all clothing, body wireframe, and hands and feet to image 1. Preserve the hair of Alpina and Mari. Keep monochrome shaded clay with visible thin gray quad topology on every surface. No labels or props. Local in-place retouching only. Highest available quality.
```

Спереди в три четверти

```text
Use case: precise-object-edit. Edit input 1, a square 1024 × 1024 monochrome gray clay wireframe illustration of three adult fictional women. Return the same complete image at the same square dimensions and composition. Required camera angle: front-left three-quarter view, keeping the natural perspective compression of the far eye. Only two regions receive intentional changes: eye openings on each face, and Hoshi's entire hairstyle on the right.

EYES: Show a clearly readable graduated difference in vertical eyelid opening while preserving each woman's existing neutral closed-mouth expression, overall head proportions, eye-corner spacing, eyebrow shape, pupil direction, and exposure.
• Left figure Alpina: visibly the narrowest and most horizontally elongated eyes. Lower the upper eyelid through the top part of her iris and use long gently upturned almond contours and a low lid arc. Maintain steady neutral eye contact without a squint or scowl. Input 3 is Alpina's eyelid shape reference only.
• Center figure Mari: eyes of clearly intermediate opening, quantitatively near the midpoint between Alpina and Hoshi in visible eye height relative to width. Keep a calm soft almond shape, an upper lid with medium curvature, and moderate iris exposure. Input 4 is Mari's eyelid shape reference only.
• Right figure Hoshi: clearly the most open and rounder almond eyes, with a higher upper lid and more visible iris, as on her new hairstyle reference. Keep a calm natural expression and adult character proportions, no surprised eyebrows or huge pupils. The ordering in height-to-width aperture from smallest to largest must be unmistakable: Alpina < Mari < Hoshi.

HAIR: Only on Hoshi, replace her old curled bob entirely with the hairstyle seen on the last 45° figure in input 2. This is a low, smooth parted crown with a defined near-center split and broad face-framing wings, layered mid-length bob ending around neck level, three broad tapered layers that flip distinctly outward on the sides and back, and one wide solid pale ivory lock on her anatomical left sweeping from the part along the temple to ear level. Follow the new reference silhouette and directly match its lock grouping and direction. Her previous high projecting curl and rounded ringlets are completely absent. In this edit use input 2 for Hoshi's hair only, with the same cool thin quad-wireframe lines flowing across its surfaces. Hoshi's existing face identity, chin position, neck, cord, and oval pendant stay in place.

Lock the canvas, flat warm gray background, floor line, relative figure size, original stance and spacing, body and head positions, all clothing, body wireframe, and hands and feet to image 1. Preserve the hair of Alpina and Mari. Keep monochrome shaded clay with visible thin gray quad topology on every surface. No labels or props. Local in-place retouching only. Highest available quality.
```

</details>

<details>
<summary>Промпты ImageGen для уточнения пропорций Хоши</summary>

Анфас

```text
Use case: precise-object-edit. Carefully retouch this existing crop of a shaded gray wireframe model of Hoshi, an adult fictional character in an opaque white athletic-style satin character-reference outfit. Return the same tightly registered crop, portrait framing, angle (strict front), reference stance and matte gray backdrop. Make just these subtle shape adjustments.
1. Increase the visible eye opening and apparent eye size about 7–9%, mostly by lifting the upper eyelid slightly and including a little more visible iris. On a front or three-quarter view do this to both eyes consistently with camera perspective. Keep the eye centers, gaze, brows, expression, face shape, nose and mouth.
2. Fit her existing opaque top over a clearly but moderately smaller bust, about 12–15% less projection than the current shape. Keep her natural anatomy and garment construction.
3. Make a slight reduction in posterior projection, about 5–7%, wherever visible in this viewpoint. Maintain the relaxed pelvis, thigh silhouette and neutral posture.
In front view, make the visible top's fullness modestly smaller and soften the rounded volume under the existing neckline, keeping the original shoulder width, torso silhouette, and strap positions. The rear contour is fully occluded in this view, so preserve the width of the hips and thighs.
Protect the existing face identity, parted outward-layered short hairstyle, the one pale lock, oval pendant, both arms and garment details. Preserve the framing, exact region placement, technical wire grid style, gray material, background color and grayscale lighting. The wires around the three changed areas follow the adjusted shapes, with soft studio shading. High fidelity local retouch and highest available quality.
```

Левый профиль

```text
Use case: precise-object-edit. Carefully retouch this existing crop of a shaded gray wireframe model of Hoshi, an adult fictional character in an opaque white athletic-style satin character-reference outfit. Return the same tightly registered crop, portrait framing, angle (strict left profile), reference stance and matte gray backdrop. Make just these subtle shape adjustments.
1. Increase the visible eye opening and apparent eye size about 7–9%, mostly by lifting the upper eyelid slightly and including a little more visible iris. On a front or three-quarter view do this to both eyes consistently with camera perspective. Keep the eye centers, gaze, brows, expression, face shape, nose and mouth.
2. Fit her existing opaque top over a clearly but moderately smaller bust, about 12–15% less projection than the current shape. Keep her natural anatomy and garment construction.
3. Make a slight reduction in posterior projection, about 5–7%, wherever visible in this viewpoint. Maintain the relaxed pelvis, thigh silhouette and neutral posture.
Pull the foremost contour of the chest in by about 7 to 10 pixels in the supplied 265 px wide input and redrape the same satin top over it. Pull the furthest back point of the clothed seat contour inward by about 4 to 6 input pixels, tapering the adjustment smoothly into the original waist and upper rear thigh. Keep chest wall, waist, hip-bone width, thigh and visible arm placement.
Protect the existing face identity, parted outward-layered short hairstyle, the one pale lock, oval pendant, both arms and garment details. Preserve the framing, exact region placement, technical wire grid style, gray material, background color and grayscale lighting. The wires around the three changed areas follow the adjusted shapes, with soft studio shading. High fidelity local retouch and highest available quality.
```

Спереди в три четверти

```text
Use case: precise-object-edit. Carefully retouch this existing crop of a shaded gray wireframe model of Hoshi, an adult fictional character in an opaque white athletic-style satin character-reference outfit. Return the same tightly registered crop, portrait framing, angle (front left three-quarter view), reference stance and matte gray backdrop. Make just these subtle shape adjustments.
1. Increase the visible eye opening and apparent eye size about 7–9%, mostly by lifting the upper eyelid slightly and including a little more visible iris. On a front or three-quarter view do this to both eyes consistently with camera perspective. Keep the eye centers, gaze, brows, expression, face shape, nose and mouth.
2. Fit her existing opaque top over a clearly but moderately smaller bust, about 12–15% less projection than the current shape. Keep her natural anatomy and garment construction.
3. Make a slight reduction in posterior projection, about 5–7%, wherever visible in this viewpoint. Maintain the relaxed pelvis, thigh silhouette and neutral posture.
Make the bust read like the same more modest chest shape as a roughly 7 to 10 pixel reduction in projection on the corresponding 265 px wide side view. Keep the existing neckline and shoulder strap placements, lower hem, waist and ribcage. Slightly reduce the rear volume only where its contour is seen. Do not narrow the pelvis or legs.
Protect the existing face identity, parted outward-layered short hairstyle, the one pale lock, oval pendant, both arms and garment details. Preserve the framing, exact region placement, technical wire grid style, gray material, background color and grayscale lighting. The wires around the three changed areas follow the adjusted shapes, with soft studio shading. High fidelity local retouch and highest available quality.
```

</details>

<details>
<summary>Промпты ImageGen для сверки раскрытия глаз</summary>

Анфас

```text
Use case: precise-object-edit. Retouch ONLY the eyelid openings on the supplied head lineup of three adult fictional game characters. Input 1 is the entire edit target, a 1024 × 365 wide cropped band from a gray technical clay wireframe drawing in orthographic front, both eyes visible. Match the formation and position of the original pixels everywhere outside the set of eyelids, irises and immediate lash line. Keep the wide framing, exact facial position, head size, hair silhouettes, expressions, wire density, grayscale materials, and background.
The leftmost woman, Alpina (short smooth bob, prominent ear cuff): lengthen the eye openings HORIZONTALLY about 8–10%, primarily at the outer corner(s), and keep the narrow almond-shaped vertical aperture and her composed gaze. Eyes read a touch wider, still the narrowest vertically.
The center woman, Mari (long pale wavy hair, pearl studs): lengthen her eye openings HORIZONTALLY about 8–10%, keeping the softly open natural almond shape. Her opening is vertically medium, between Alpina and Hoshi.
The rightmost woman is Hoshi (winged three-tier bob and pale lock). Her eye opening here needs about one-third more vertical clearance (target 20–21 instead of about 15–16 pixels in the 1024-pixel-wide input). Give the lid a higher, smoothly rounded upper arc, subtly lower the bottom edge, and let the iris appear slightly rounder and more fully visible. Keep a warm, innocent but neutral gaze, without a surprised eyebrow raise. The two eyes are balanced in the front view.
Input 2 is a magnified crop of Hoshi’s approved profile eye, for eye-opening height and iris proportion only. Preserve this size when rotating to the current view.
Do not replace faces or invent new features. No exaggerated cartoon face, no colored areas, no markings, no new crop, no labels. Use highest available quality.
```

Спереди в три четверти

```text
Use case: precise-object-edit. Retouch ONLY the eyelid openings on the supplied head lineup of three adult fictional game characters. Input 1 is the entire edit target, a 1024 × 365 wide cropped band from a gray technical clay wireframe drawing in orthographic front-left three quarters. Match the formation and position of the original pixels everywhere outside the set of eyelids, irises and immediate lash line. Keep the wide framing, exact facial position, head size, hair silhouettes, expressions, wire density, grayscale materials, and background.
The leftmost woman, Alpina (short smooth bob, prominent ear cuff): lengthen the eye openings HORIZONTALLY about 8–10%, primarily at the outer corner(s), and keep the narrow almond-shaped vertical aperture and her composed gaze. Eyes read a touch wider, still the narrowest vertically.
The center woman, Mari (long pale wavy hair, pearl studs): lengthen her eye openings HORIZONTALLY about 8–10%, keeping the softly open natural almond shape. Her opening is vertically medium, between Alpina and Hoshi.
The rightmost woman is Hoshi (winged three-tier bob and pale lock). Her near eye opening needs about 15–20% more vertical clearance (target 20–21 pixels in the 1024-pixel-wide input instead of about 17). Make both eyes visibly rounder and more open with a gentle youthful expression on an adult face. Keep the far eye naturally narrower horizontally in the perspective, while its opening is similar in height.
Input 2 is a magnified crop of Hoshi’s approved profile eye, for eye-opening height and iris proportion only. Preserve this size when rotating to the current view.
Do not replace faces or invent new features. No exaggerated cartoon face, no colored areas, no markings, no new crop, no labels. Use highest available quality.
```

Левый профиль

```text
Use case: precise-object-edit. Retouch ONLY the eyelid openings on the supplied head lineup of three adult fictional game characters. Input 1 is the entire edit target, a 1024 × 365 wide cropped band from a gray technical clay wireframe drawing in strict left profile. Match the formation and position of the original pixels everywhere outside the set of eyelids, irises and immediate lash line. Keep the wide framing, exact facial position, head size, hair silhouettes, expressions, wire density, grayscale materials, and background.
The leftmost woman, Alpina (short smooth bob, prominent ear cuff): lengthen the eye openings HORIZONTALLY about 8–10%, primarily at the outer corner(s), and keep the narrow almond-shaped vertical aperture and her composed gaze. Eyes read a touch wider, still the narrowest vertically.
The center woman, Mari (long pale wavy hair, pearl studs): lengthen her eye openings HORIZONTALLY about 8–10%, keeping the softly open natural almond shape. Her opening is vertically medium, between Alpina and Hoshi.
The rightmost woman is Hoshi (winged three-tier bob and pale lock). Hoshi's eye on the right figure is the approved reference and stays pixel-identical. Do not retouch her in any way.
Return the original head crops and revise only the left and center eye(s).
Do not replace faces or invent new features. No exaggerated cartoon face, no colored areas, no markings, no new crop, no labels. Use highest available quality.
```

</details>
