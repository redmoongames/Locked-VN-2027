#!/usr/bin/env python3
"""Draw Max's strike poses and effects on the exploration pixel grid."""

import json
import math
from pathlib import Path

from PIL import Image, ImageChops, ImageColor, ImageDraw, ImageOps


ROOT = Path(__file__).resolve().parents[2]
ART = ROOT / "Assets/Mansion"
CELL = 64
FRAME_MS = (60, 80, 50, 70, 70, 80)

OUTLINE = "#0b1020"
SHIRT = ("#1a2941", "#233752", "#385778")
PANTS = ("#111a2e", "#1a2941", "#233752")
SHOES = ("#18142a", "#382c4d", "#524262")
SKIN = ("#aa7657", "#d2986a", "#e5bd91")

# Head offset, shoulder centre, hip centre, hands (elbow, fist), planted heels.
# The striking arm is the second arm in each pose.
POSES = {
    "down": (
        ((0, 0), (32, 27), (32, 34), ((26, 31), (28, 33)), ((38, 29), (38, 25)), ((28, 42), (35, 42))),
        ((1, 1), (33, 28), (32, 35), ((27, 31), (29, 34)), ((40, 29), (42, 27)), ((27, 42), (36, 41))),
        ((-1, 2), (31, 29), (32, 35), ((35, 32), (36, 34)), ((27, 35), (24, 40)), ((27, 43), (36, 40))),
        ((-2, 2), (30, 29), (31, 35), ((34, 32), (35, 34)), ((25, 34), (21, 36)), ((26, 42), (36, 40))),
        ((-1, 1), (31, 28), (31, 35), ((36, 31), (36, 34)), ((26, 32), (25, 35)), ((27, 42), (36, 41))),
        ((0, 0), (32, 27), (32, 34), ((37, 31), (37, 33)), ((27, 31), (27, 34)), ((28, 42), (35, 42))),
    ),
    "up": (
        ((0, 0), (32, 27), (32, 34), ((37, 30), (37, 33)), ((26, 28), (24, 26)), ((28, 42), (35, 42))),
        ((-1, 1), (31, 28), (32, 35), ((37, 30), (36, 33)), ((24, 28), (22, 24)), ((27, 42), (35, 42))),
        ((1, -2), (33, 25), (32, 33), ((28, 28), (27, 32)), ((37, 22), (40, 16)), ((28, 42), (36, 40))),
        ((2, -1), (34, 26), (32, 34), ((29, 29), (27, 32)), ((40, 25), (44, 21)), ((28, 42), (37, 40))),
        ((1, 0), (33, 27), (32, 34), ((28, 30), (27, 32)), ((39, 29), (40, 28)), ((28, 42), (36, 41))),
        ((0, 0), (32, 27), (32, 34), ((27, 30), (27, 33)), ((37, 30), (37, 33)), ((28, 42), (35, 42))),
    ),
    "right": (
        ((-1, 0), (31, 27), (31, 34), ((34, 30), (36, 28)), ((27, 30), (28, 27)), ((27, 42), (35, 42))),
        ((-3, 1), (29, 28), (30, 35), ((34, 31), (36, 29)), ((24, 28), (22, 24)), ((26, 42), (35, 41))),
        ((3, 0), (34, 27), (32, 34), ((31, 31), (28, 33)), ((39, 27), (46, 26)), ((26, 42), (38, 42))),
        ((4, 1), (35, 28), (33, 35), ((31, 31), (28, 33)), ((40, 31), (44, 33)), ((27, 42), (39, 42))),
        ((2, 1), (33, 28), (33, 35), ((31, 31), (29, 34)), ((38, 32), (39, 34)), ((28, 42), (37, 42))),
        ((0, 0), (32, 27), (32, 34), ((34, 30), (36, 29)), ((30, 31), (31, 34)), ((29, 42), (35, 42))),
    ),
}

# Centre, radii, and the arc angles for each successive drawing.
SWEEPS = {
    "down": ((32, 35), (26, 18), ((-24, -2), (-28, 22), (-12, 118), (40, 158), (99, 174), (0, 0))),
    "up": ((32, 25), (27, 18), ((183, 199), (174, 218), (194, 313), (245, 354), (307, 373), (0, 0))),
    "right": ((35, 28), (23, 19), ((-88, -67), (-99, -42), (-81, 33), (-22, 83), (39, 106), (0, 0))),
}

PARTICLES = {
    "down": ((), ((53, 38),), ((12, 47), (21, 57), (49, 53), (37, 58)), ((5, 43), (15, 54), (32, 59), (51, 47)), ((8, 41), (16, 54), (25, 58)), ((7, 42), (15, 55))),
    "up": ((), ((9, 18),), ((17, 7), (27, 4), (49, 8), (57, 14)), ((16, 6), (38, 3), (55, 9), (61, 21)), ((56, 9), (62, 18), (53, 24)), ((61, 16), (54, 24))),
    "right": ((), ((43, 9),), ((49, 9), (57, 14), (61, 23), (59, 39)), ((54, 12), (62, 30), (58, 46), (44, 50)), ((57, 45), (43, 52), (53, 36)), ((58, 46), (43, 53))),
}


def source_frame(name, palette, cell):
    source = Image.open(ART / "Third-Party/Mana-Seed" / f"{name}.png").convert("RGBA")
    x, y = cell % 16 * CELL, cell // 16 * CELL
    frame = source.crop((x, y, x + CELL, y + CELL))
    spec = json.loads((ART / "Palettes" / f"mana_{palette}.json").read_text())
    colours = {ImageColor.getrgb(k): ImageColor.getrgb(v) for k, v in spec["colors"].items()}
    nearest = [ImageColor.getrgb(c) for c in spec["nearest_colors"]]
    for y in range(CELL):
        for x in range(CELL):
            r, g, b, a = frame.getpixel((x, y))
            if a < spec["alpha_threshold"]:
                frame.putpixel((x, y), (0, 0, 0, 0))
                continue
            rgb = (r, g, b)
            if rgb not in colours:
                colours[rgb] = min(nearest, key=lambda c: sum((v - s) ** 2 for v, s in zip(c, rgb)))
            frame.putpixel((x, y), (*colours[rgb], 255))
    return frame


def idle_frame(cell):
    frame = Image.new("RGBA", (CELL, CELL))
    for name, palette in (("body", "body"), ("shoes", "shoes"), ("pants", "max_pants"),
                          ("shirt", "max_shirt"), ("hair_max", "max_hair")):
        frame.alpha_composite(source_frame(name, palette, cell))
    return frame


def pose_frame(idle, direction, pose):
    head, (sx, sy), (hx, hy), guard, strike, feet = pose
    frame = Image.new("RGBA", (CELL, CELL))
    d = ImageDraw.Draw(frame)

    def leg(start, foot, front):
        x, y = foot
        knee = ((start[0] + x) // 2, y - 4)
        d.line((start, knee, foot), fill=OUTLINE, width=6)
        d.line((start, knee, foot), fill=PANTS[1 if front else 0], width=4)
        d.line((start, knee), fill=PANTS[2 if front else 1], width=1)
        toe = x + (2 if direction == "right" or front else -2)
        d.rectangle((min(x, toe) - 1, y - 1, max(x, toe) + 1, y + 1), fill=OUTLINE)
        d.line(((min(x, toe), y), (max(x, toe), y)), fill=SHOES[2 if front else 1], width=1)

    def arm(shoulder, shape, front):
        elbow, (x, y) = shape
        fist = (x, y)
        d.line((shoulder, elbow, fist), fill=OUTLINE, width=5, joint="curve")
        d.line((elbow, fist), fill=SKIN[1 if front else 0], width=3)
        d.line((shoulder, elbow), fill=SHIRT[1 if front else 0], width=4)
        d.line((shoulder, elbow), fill=SHIRT[2 if front else 1], width=1)
        d.polygon(((x-1, y-2), (x+1, y-2), (x+2, y-1), (x+2, y+1),
                   (x+1, y+2), (x-1, y+2), (x-2, y+1), (x-2, y-1)),
                  fill=SKIN[1 if front else 0], outline=OUTLINE)
        d.point((x, y-1), fill=SKIN[2 if front else 1])

    leg((hx-2, hy), feet[0], False)
    leg((hx+2, hy), feet[1], True)
    facing_side = direction == "right"
    guard_shoulder = (sx + (2 if facing_side else 3), sy + 2)
    strike_shoulder = (sx - (2 if facing_side else 3), sy + 2)
    if strike[0][0] > guard[0][0]:
        guard_shoulder, strike_shoulder = strike_shoulder, guard_shoulder
    arm(guard_shoulder, guard, False)
    if direction == "up":
        arm(strike_shoulder, strike, True)
    half = 4 if facing_side else 5
    d.polygon(((sx-half+1, sy-2), (sx+half-1, sy-2), (sx+half, sy+1),
               (hx+3, hy+1), (hx-3, hy+1), (sx-half, sy+1)),
              fill=SHIRT[1], outline=OUTLINE)
    d.line(((sx-half+2, sy), (sx+half-2, sy)), fill=SHIRT[2])
    d.line(((hx-2, hy), (hx+2, hy)), fill=SHIRT[0])
    if direction != "up":
        arm(strike_shoulder, strike, True)
    frame.alpha_composite(idle.crop((0, 10, CELL, 27)), (head[0], 10 + head[1]))
    return frame


def effect_frame(direction, frame):
    image = Image.new("RGBA", (CELL, CELL))
    d = ImageDraw.Draw(image)
    (cx, cy), (rx, ry), angles = SWEEPS[direction]
    start, end = angles[frame]
    thickness = (1.1, 2.4, 7.0, 5.0, 1.8, 0)[frame]

    def edge(progress, offset):
        theta = math.radians(start + (end - start) * progress)
        return (round(cx + (rx + offset) * math.cos(theta)),
                round(cy + (ry + offset) * math.sin(theta)))

    def ribbon(inner, outer, a, b, fill):
        points = [a + (b - a) * i / 32 for i in range(33)]
        taper = lambda t: math.sin(math.pi * t) ** 0.72
        d.polygon([edge(t, outer * taper(t)) for t in points] +
                  [edge(t, inner * taper(t)) for t in reversed(points)], fill=fill)

    if thickness:
        ribbon(-thickness, 1.8, 0, 1, (104, 106, 207, (60, 110, 150, 128, 88)[frame]))
        ribbon(-thickness * 0.7, 0, .08, .96, (153, 172, 246, (120, 185, 240, 218, 145)[frame]))
        if frame in (2, 3):
            ribbon(-thickness * 0.34, 0.1, .32, .91, (224, 245, 255, 255))
            for a, b in ((.22, .31), (.46, .52)):
                d.line((edge(a, 2.5), edge(b, 2.5)), fill=(162, 200, 247, 185))
    for i, (x, y) in enumerate(PARTICLES[direction][frame]):
        if frame == 2 and i % 2 == 0:
            d.line((x-1, y, x+1, y), fill=(177, 201, 255, 230))
            d.line((x, y-1, x, y+1), fill=(177, 201, 255, 230))
            d.point((x, y), fill=(243, 249, 255, 255))
        else:
            d.point((x, y), fill=(191, 212, 255, (0, 125, 255, 225, 160, 88)[frame]))
    return image


def mirror(frame):
    # Keep the foot origin on x=32 when reflecting an even-width cell.
    return ImageChops.offset(ImageOps.mirror(frame), 1, 0)


def save_atlas(path, rows):
    sheet = Image.new("RGBA", (CELL * len(FRAME_MS), CELL * len(rows)))
    for row, frames in enumerate(rows):
        for column, frame in enumerate(frames):
            sheet.paste(frame, (column * CELL, row * CELL))
    sheet.save(path, optimize=True)


def save_preview(path, poses, effects, idle):
    frames = []
    for index in (-1, *range(len(FRAME_MS))):
        strip = Image.new("RGB", (4 * CELL, CELL - 5), "#191d2d")
        for row in range(4):
            tile = Image.new("RGBA", (CELL, CELL), "#191d2d")
            d = ImageDraw.Draw(tile)
            d.rectangle((0, 44, CELL - 1, CELL - 1), fill="#1e2435")
            d.ellipse((23, 41, 41, 46), fill="#121522")
            body = idle[row] if index < 0 else poses[row][index]
            fx = None if index < 0 else effects[row][index]
            if fx is not None and row == 1:
                tile.alpha_composite(fx)
            tile.alpha_composite(body)
            if fx is not None and row != 1:
                tile.alpha_composite(fx)
            strip.paste(tile.crop((0, 1, CELL, CELL - 4)), (row * CELL, 0))
        frames.append(strip.resize((strip.width * 4, strip.height * 4), Image.Resampling.NEAREST))
    frames[0].save(path, save_all=True, append_images=frames[1:], loop=0,
                   duration=(450, *FRAME_MS), disposal=1)


def main():
    idle = {direction: idle_frame(cell) for direction, cell in (("down", 0), ("up", 16), ("right", 32))}
    pose = {direction: [pose_frame(idle[direction], direction, frame) for frame in POSES[direction]]
            for direction in POSES}
    fx = {direction: [effect_frame(direction, frame) for frame in range(len(FRAME_MS))]
          for direction in POSES}
    for sequence in (pose, fx):
        sequence["left"] = [mirror(frame) for frame in sequence["right"]]
    idle["left"] = mirror(idle["right"])
    directions = ("down", "up", "left", "right")
    characters = [pose[d] for d in directions]
    effects = [fx[d] for d in directions]
    effects_dir = ROOT / "Assets" / "VFX"
    effects_dir.mkdir(parents=True, exist_ok=True)
    save_atlas(ART / "Characters/max_mana_strike.png", characters)
    save_atlas(effects_dir / "max_strike.png", effects)
    preview = ROOT / ".chatgpt/Max-Strike/max-strike.gif"
    preview.parent.mkdir(parents=True, exist_ok=True)
    save_preview(preview, characters, effects, [idle[d] for d in directions])


if __name__ == "__main__":
    main()
