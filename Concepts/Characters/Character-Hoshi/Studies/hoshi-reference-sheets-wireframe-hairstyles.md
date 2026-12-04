# Причёски Хоши в стиле wireframe

Пять ростовых листов по [исходной иллюстрации](<../References/(default)-hoshi-wireframe-90-135-180.png>). На каждом листе три ракурса 90°, 135° и 180°. Волосы собраны из крупных прядей с редкой четырёхугольной сеткой. Светлый локон остаётся у левого виска.

- [Округлый боб](<(default)-hoshi-wireframe-01-rounded-bob.png>)
- [Асимметричная бикси](<(default)-hoshi-wireframe-02-asymmetric-bixie.png>)
- [Шэг с отогнутыми концами](<(default)-hoshi-wireframe-03-layered-shag.png>)
- [Прямые волосы до лопаток](<(default)-hoshi-wireframe-04-straight-midi.png>)
- [Низкий хвост](<(default)-hoshi-wireframe-05-low-ponytail.png>)

## Шэг спереди

[Передний ростовой лист](<(default)-hoshi-wireframe-03-layered-shag-front-315-000-045.png>) показывает выбранную причёску в ракурсах 315°, 0° и 45°. Хоши одета в спортивную майку и облегающие шорты до середины бедра.

<details>
<summary>Промпт встроенного ImageGen для передних ракурсов</summary>

```text
Use case: stylized-concept. Create a highest-quality full-body technical 3D character-model sheet of Hoshi, an adult fictional game character, in three front views. Use the supplied sheet for its simplified hair sculpt, neutral face, full-body scale, studio backdrop and soft gray shaded quad-wireframe look. Dress her in an opaque athletic tank top and plain fitted cycling shorts ending mid-thigh, both in matte light gray, with a small oval pendant on a cord. Professional anatomy-neutral game development study in a relaxed upright pose, arms at sides. The focus is the selected shoulder-skimming layered shag: smooth center-parted crown, three distinctive broad swept-back tiers with sculpted outward-flipped ends, sparse four-sided topology on broad hair surfaces, one wide pale ivory lock rooted at Hoshi's anatomical LEFT temple. Use the same haircut across the entire sheet, same head size and hairstyle scale as the reference. No oversized high crest or tiny extra strands.

Use three equally spaced panels at the original scale and head and floor heights, with exact unobtrusive angle headings. Left “315°”: front three-quarter looking to screen right, camera on her right side, her right shoulder nearer to viewer; both eyes visible with far eye foreshortened; pale lock only on far side if visible. Center “0°”: straight front, face and torso square to camera, pale lock on screen right. Right “45°”: front three-quarter looking to screen left, camera on her left side, her left shoulder nearer to viewer; both eyes visible with far eye foreshortened; single pale lock visible near her left eye, on screen right of the nose. Left and right are complementary angles of the same pose. Face, shoulders, pelvis, and feet all rotate in unison. Entire figure from crown to soles included in each panel. Warm gray studio backdrop, delicate regular mesh visible on clay surfaces, gentle soft lighting. Match the landscape 3:2 framing and shared floor line of the attached image. Plain presentation with only the three angle headings.
```

</details>

<details>
<summary>Промпты встроенного ImageGen</summary>

В общей части `[HAIRSTYLE]` заменяется описанием выбранной причёски.

```text
Use case: precise-object-edit. Highest available native quality. This is a hair-only variant of the supplied raster shaded quad-wireframe turnaround of adult Hoshi. Replace the entire hairstyle in each of the three panels with this one design viewed from the three original angles: [HAIRSTYLE] Greatly simplify the previous hairstyle. Model the hair as a few broad clean connected masses with smooth matte surfaces, a sparse coherent quadrilateral mesh with large cells (much larger than in the reference hair), and crisp silhouettes. Avoid individual strands, small curls, secondary grooves, noisy dense topology, elaborate layered styling, and the original giant top curl. Consistently keep exactly one ivory lock at Hoshi's anatomical left temple; it should be visible as the appropriate angle allows, and no second streak should appear on the opposite side. Keep Hoshi recognizable and the same hair geometry consistent across all viewpoints. Preserve the rest of the source illustration as closely as possible, including facial identity, proportions, hands, feet, outfit and seams, pendant, soft gray clay material, warm gray background, head and body directions, poses, lighting, exact camera scale, composition and floor line. Keep the single row of full body angles with exact original labels “90°” (strict left profile), “135°” (left rear three-quarters), and “180°” (straight rear). Change the hair only. Maintain the landscape 3:2 sheet and matching head and feet registration.
```

**Округлый боб**

```text
A short chin-length rounded bob with softly tucked-under ends, long side-swept fringe and a smooth rounded back. Use only a single cap-like back volume and two gentle face-framing panels per side. The nape is covered and the ears mostly hidden. The one ivory lock is a wide flat ribbon within the left temple section. No curled crest.
```

**Асимметричная бикси**

```text
An asymmetric short pixie-bob (bixie) with a clean tapered, clearly exposed nape and ear contours and one large diagonal top sweep. Keep the longest section above the jaw and the side opposite the pale lock shorter. No shaved pattern or undercut lines. Use four or five broad sculpted masses total. The one wide ivory lock follows the diagonal fringe on the character's left.
```

**Шэг с отогнутыми концами**

```text
An airy shoulder-skimming layered shag, with an open nape silhouette and three very large outward-flipped layer ends visible from the side. Make the top softly tousled in just two volumes, with a long split curtain fringe. Make the outward angular ends the main differentiator. The single pale lock is within the left temple curtain panel. Use only broad clean overlapping volumes, and no small strand marks.
```

**Прямые волосы до лопаток**

```text
Sleek straight medium-length hair loose to the upper shoulder blades, clean soft side part and one simple face-framing section. Seen from the rear, use a calm continuous back curtain with a blunt subtly rounded hem. Smooth panels with almost no splits or individual strands. The one left-temple ivory section stays distinct and integrated into the left face-framing panel. Keep the wrap around the skull flat rather than puffed.
```

**Низкий хвост**

```text
A short low ponytail tied precisely at the nape with one plain small tie, and a soft side-part with a single loose swept bang. Expose the ears and neck silhouette above the tie. The ponytail is one broad slightly curved tapered volume ending above the shoulder blades, with two simple big sections at most. From behind show the centered tie clearly. One ivory lock in the loose left temple bang only.
```

Для округлого боба и прямых волос дополнительно уточнён ракурс головы на 135°.

```text
Use case: precise-object-edit. Highest native quality. In image 1, correct ONLY the head and hairstyle of the MIDDLE figure under “135°”. The torso already shows a correct rear-left three-quarter view; turn the head to match this torso, with the back-left side of the head dominant, looking in the exact same direction as the torso and feet. At this rear angle no visible eye, eyebrow, nose, lip or face contour. The back of the head should occlude the face as it does on the middle figure of image 2, the orientation reference. The rounded skull and larger plane of visible rear hair should make the turn obvious. Maintain precisely the current hairstyle from image 1, including its length, sparse quad-wireframe lines, continuous smooth surfaces and single pale lock rooted at Hoshi's left temple. Only show the pale lock at the left edge if appropriate for this rotation. Image 2 is for head direction only. Keep the left and right figures, all bodies below hair and neckline, scale, background, floor and labels exactly as in image 1. Keep all three figures full height and the same 3:2 canvas.
```

</details>
