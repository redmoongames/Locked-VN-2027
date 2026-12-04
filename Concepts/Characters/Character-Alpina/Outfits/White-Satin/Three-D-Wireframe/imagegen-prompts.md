# Промпты ImageGen

Использован встроенный ImageGen. Входы для первого прохода — [портрет Альпины](../Anime-Style/Turnaround/alpina-portrait-render.png) для лица и причёски и [восемь ортографических проекций](../../../References/Three-D/Body-Fit/alpina-body-wireframe-eight-views.png) для постановки корпуса. Для следующих проходов первый вход — [новая опора анфас, в профиль и сзади](<(default)-alpina-sculpt-design.png>). Второй вход задаёт угол. Для задних ракурсов 135° и 225° использованы отдельные кадры соответствующего угла из верхнего ряда ортографического листа.

## Опорный дизайн

> Create a completely new professional high-poly 3D sculpt/render design reference of adult woman Alpina for a game art team, in a triptych with orthographic front, exact left profile looking screen left, and exact back, in that order. This is a technical neutral character turnaround, not a photograph. Image 1 informs identity only: gray-green eyes, asymmetric chestnut bob with layered curved locks and side fringe, thin wide smooth silver cuff on the physical left ear only. Use Image 2 only to recognize the intended fuller build and grounded compact stylized proportions, DO NOT trace old anatomy or use any old pixel art. Sculpt her from scratch with a plausible mature anatomy: pelvis aligned under ribcage, healthy natural lumbar curve, stable torso volume in all views, same naturally rounded supported modest bust volume with a shallow upper slope and fuller lower curve from front and side, proportional shoulders, correctly placed elbows with the elbows and wrists visibly above and below waist respectively, wrists in line with relaxed forearms, hands relaxed next to outer thighs with thumb on the forward side and four fingers, accurate knee placement and aligned ankles, realistically formed feet flat on the floor, no duplicated digits or outlines. Volumes flow from one anatomical structure continuously. Full-coverage opaque white satin fitted camisole with rounded mid-high neckline, slim straps, modest crop, with matching opaque white high-rise fitted short satin shorts, a small dark stitched X detail centered on the front waistband. Warm light peach skin. Exactly the same adult person, stance, hair and outfit from all three angles. Hands slightly away from the torso equally on both sides so the contour is readable, feet about pelvis width set straight in a comfortable neutral stance. Artistic style: polished high-resolution high-poly 3D CGI, realistic sculpt detail in hands and face, stylized grounded anime facial identity, physically based satin with controlled shine, clean hair clumps, warm subtle subsurface shading. Plain uninterrupted cool slate-gray studio background and diffuse contact shadows directly beneath soles. Level orthographic camera no perspective, centered vertical yaw axis, parallel feet on a shared baseline, same eye levels & height in all three views, framing with full visibility from hair to toes. No labels, no grid, no props, no duplicate person in a column. Highest quality. Landscape 3:2 sheet.

## Общий промпт восьми ракурсов

> Make ONE single-frame portrait-format full-body high-poly 3D CGI character model sheet render, standing mature adult woman Alpina. This is a new image, continuing the redesigned sculpt established in Image 1. Image 1 is the canonical orthographic front/profile/back authority for the face, hair, clothes, pose, skin tone and precise body volume. Image 2 is a coarse camera-turn guide, use it for rotation only. Render the one specified camera yaw as though rotating the exact same posed high-poly asset around its vertical axis, with no change in stance, lens, sculpture, scale, hair or light. Preserve width of shoulders, supported rounded volume and slope of bust, rib cage, natural waist and broader hips, aligned knee and ankles, hands with believable thumb and four fingers, wrists relaxed. Neutral serious face, asymmetric chestnut bob with layered curved locks and side fringe, gray-green eyes, one silver cuff on the physical left ear only. Match the white opaque satin costume in Image 1 including its exact neckline, hem, straps and shorts silhouette, and keep the small dark stitched X centered at the front only when visible. Both arms rest down next to the thighs with a small consistent gap, feet grounded in the identical neutral position. Full figure from hair to toes with approximately 8% top and bottom padding. Orthographic camera at mid-body height, centered on turning axis, no perspective, tilt or foreshortening from looking above. Straight plain cool slate-gray background, quiet consistent studio light, a restrained subtle contact shadow right under the feet. Crisp high-poly surfaces and polished sculpt, readable natural anatomy and soft material shading. No typography, secondary figure, props, floor graphics, illustration strokes, framing device, text or watermark. Highest quality at native 2:3 portrait format.

## Уточнения для отдельных кадров

### 0° · Анфас

> Required view: 0°, EXACT STRAIGHT-ON FRONT. The shoulders and pelvis face the camera without any yaw. Both eyes and both foot tips fully visible. Her physical left silver cuff appears on the viewer's right.

### 45° · Спереди слева

> Required view: 45°, FRONT LEFT THREE-QUARTER. The whole body and face point toward screen LEFT, halfway between dead front and exact left profile. Visible front of camisole, both eyes with far eye foreshortened, visible physical left silver cuff. Both feet still planted.

### 90° · Левый профиль

> Required view: 90°, EXACT LEFT PROFILE LOOKING SCREEN LEFT. The camera sees her physical left side and her left silver cuff. One eye only, her nose points fully left. Near shoulder and thigh largely overlap the far ones. Show the side slope and round lower volume beneath the top.

### 135° · Сзади слева

> Required view: 135°, REAR LEFT THREE QUARTERS, on the back corner, camera halfway from pure rear to pure profile. Image 2 is the precise camera angle for the whole head, chest, pelvis and feet. Match its facing and occlusion strictly, with the featureless back of the bob hiding almost all of the profile. The back is broad and the nearest shoulder blocks the front of the bust. A tiny part of the near lateral convex contour can just peek at the left of the arm at the chest, consistent with the body in the exact profile of Image 1. No front neckline, no visible eye, no view into either side of the front panel, no face looking to the side independently. The top's back and both back straps remain readable, the shorts are the same fitted white satin shorts, with a clean rear seam and no decorative stitches at the back. Do not inflate or project the chest further than the canonical side profile. The camera view must read as halfway between exact back and profile, rather than a mostly side picture. Single portrait image, never a sheet.

### 180° · Вид сзади

> Required view: 180°, EXACT REAR. Back of skull, back of camisole, posterior pelvis, calf and heels centered. Both shoulders equally visible. Face, nose, eyes and front stitching are completely occluded. Feet point away, both heels are visible.

### 225° · Сзади справа

> Required view: 225°, REAR RIGHT THREE QUARTERS, on the back corner, camera halfway from pure rear to pure profile. Image 2 is the precise camera angle for the whole head, chest, pelvis and feet. Match its facing and occlusion strictly, with the featureless back of the bob hiding almost all of the profile. The back is broad and the nearest shoulder blocks the front of the bust. A tiny part of the near lateral convex contour can just peek at the right of the arm at the chest, consistent with the body in the exact profile of Image 1. No front neckline, no visible eye, no view into either side of the front panel, no face looking to the side independently. The top's back and both back straps remain readable, the shorts are the same fitted white satin shorts, with a clean rear seam and no decorative stitches at the back. Do not inflate or project the chest further than the canonical side profile. The camera view must read as halfway between exact back and profile, rather than a mostly side picture. Single portrait image, never a sheet.

### 270° · Правый профиль

> Required view: 270°, EXACT RIGHT PROFILE LOOKING SCREEN RIGHT. The camera sees her physical right side, with a bare ear. One eye only, the nose points fully right. Near shoulder and thigh largely overlap the far ones. Maintain the same rounded side silhouette at the same height as the left profile.

### 315° · Спереди справа

> Required view: 315°, FRONT RIGHT THREE-QUARTER. The whole body and face point toward screen RIGHT, halfway between exact right profile and dead front. Visible front camisole, both eyes with far eye foreshortened. No ear cuff on the near side. Both feet flat and pointing with the pelvis.
