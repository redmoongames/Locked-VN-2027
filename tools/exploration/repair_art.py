#!/usr/bin/env python3
"""Draw the repair components shared by the mansion furniture generator."""

from pathlib import Path
from random import Random

from PIL import Image, ImageDraw

EXPLORATION = Path(__file__).resolve().parents[2] / "assets" / "exploration"
BED_SIZE = (55, 67)
LANTERN_SIZE = (25, 30)
WINDOW_SIZE = (64, 48)
WINDOW_LAST_FRAME = 39
SHADE_DOWN_FRAME = 29


def pixels(size):
    return Image.new("RGBA", size)


def wood(draw, points, grain, shade="#685446", edge="#443833"):
    draw.polygon(points, fill=shade)
    draw.line(grain, fill="#a17e5f")
    draw.line((points[-1], points[-2]), fill=edge)


def dust(draw, x, y, age, seed, count):
    if not 0 <= age < 7:
        return
    rng = Random(seed)
    for i in range(count):
        vx = rng.uniform(-2.2, 2.2)
        arc = rng.uniform(1.7, 3.8)
        px = x + round(vx * (age + 1))
        py = y - round(arc * age - .42 * age * age)
        alpha = (202 if i % 3 == 0 else 156) - age * 23
        fill = (202, 168, 126, alpha)
        if age < 3 and i % 3 == 0:
            draw.line((px, py, px + 1, py + 1), fill=fill)
        else:
            draw.point((px, py), fill=fill)


def bed_mattress():
    mattress = pixels((24, 30))
    d = ImageDraw.Draw(mattress)
    d.rounded_rectangle((0, 0, 23, 29), radius=3, fill="#a49983", outline="#5f564e")
    d.rounded_rectangle((1, 0, 22, 26), radius=3, fill="#b9ad93", outline="#e0cfac")
    d.line((2, 27, 21, 27), fill="#776e5f")
    for pos in (4, 10, 16):
        d.line((pos, 28, pos + 1, 28), fill="#c4b397")
    return mattress


def bed_cover():
    cover = pixels((24, 25))
    draw = ImageDraw.Draw(cover)
    draw.rounded_rectangle((0, 0, 23, 24), radius=2, fill="#435c60", outline="#32474c")
    draw.line((1, 1, 22, 1), fill="#788b86")
    draw.line([(2, 6), (17, 6), (21, 9)], fill="#526e70")
    draw.rectangle((1, 14, 22, 22), fill="#6c454d")
    draw.line((2, 15, 21, 15), fill="#9c6770")
    draw.line((2, 20, 21, 20), fill="#9b7468")
    for x in range(3, 22, 3):
        draw.point((x, 22), fill="#ad9276")
    return cover


def lantern_frame(frame):
    img = pixels(LANTERN_SIZE)
    draw = ImageDraw.Draw(img)
    x, y = 7, 8
    draw.ellipse((x - 3, y + 15, x + 13, y + 18), fill=(16, 18, 19, 150))
    draw.rounded_rectangle((x, y + 11, x + 10, y + 16), radius=2, fill="#634739", outline="#362b28")
    draw.line((x + 2, y + 13, x + 8, y + 13), fill="#936a4e")
    draw.line((x + 5, y + 12, x + 5, y + 8), fill="#524231")
    if frame < 3:
        draw.line([(x + 1, y + 11), (x, y + 7), (x + 2, y + 4), (x + 4, y + 7),
                   (x + 3, y + 9), (x + 6, y + 11)], fill="#789092")
        draw.line([(x + 9, y + 11), (x + 9, y + 8), (x + 6, y + 6)], fill="#5a7176")
    elif frame < 5:
        draw.line((x + 10, y + 3, x + 14, y + 6 - (frame - 3) * 2), fill="#849394")
        draw.point((x + 13, y + 9), fill="#6d7e81")
    else:
        lift = max(0, 7 - frame) * 2
        glass = (x + 1, y + 3 - lift, x + 9, y + 12 - lift)
        draw.rounded_rectangle(glass, radius=2, fill="#3d5158" if frame < 8 else "#ae6836",
                               outline="#87989b" if frame < 8 else "#c69965")
        draw.line((x + 2, y + 5 - lift, x + 2, y + 9 - lift), fill="#a2a19a")
        if frame >= 8:
            flame = (2, 4, 3, 5, 4, 4)[frame - 8]
            draw.line((x + 5, y + 10, x + 5, y + 10 - flame), fill="#ffb34e", width=2)
            draw.point((x + 5, y + 9), fill="#ffdf8a")
        draw.line((x + 3, y + 2 - lift, x + 7, y + 2 - lift), fill="#665040")
    if frame in (8, 9):
        draw.point((x + 5 + frame - 8, y - 1), fill="#e6a862")
        draw.point((x + 8, y + 1), fill="#bd7547")
    return img


def curtain_panel(width):
    cloth = pixels((width, 33))
    draw = ImageDraw.Draw(cloth)
    draw.polygon([(1, 0), (width - 1, 0), (width - 2, 8), (width - 1, 20), (width - 1, 31),
                  (width - 4, 32), (0, 31), (0, 19), (1, 8)], fill="#3e5157")
    for x in range(2, width - 1, 3):
        shift = int(x > width / 2)
        draw.line([(x, 1), (x - shift, 13), (x, 25), (x, 30)], fill="#536972")
        draw.line([(x - 1, 3), (x - 1, 18), (x - 1, 31)], fill="#303d46")
    draw.line((1, 30, width - 2, 30), fill="#596e71")
    for x, y in ((3, 26), (4, 28), (5, 30)):
        draw.point((x, y), fill="#a29478")
    return cloth


def shade_opening(frame):
    return max(0, frame - SHADE_DOWN_FRAME) / (WINDOW_LAST_FRAME - SHADE_DOWN_FRAME)


def window_frame(frame):
    img = pixels(WINDOW_SIZE)
    draw = ImageDraw.Draw(img)
    draw.rectangle((11, 5, 53, 43), fill=(15, 17, 26, 150))
    draw.rectangle((12, 6, 51, 42), fill="#5b493e", outline="#29292d")
    draw.line((13, 6, 50, 6), fill="#947a60")
    draw.rectangle((15, 9, 48, 38), fill="#15202b", outline="#403d40")
    for left, right, restored_at in ((16, 30, 12), (33, 47, 14)):
        if frame >= restored_at:
            draw.rectangle((left, 10, right, 37), fill="#294252")
            draw.rectangle((left + 1, 10, right, 22), fill="#36576a")
            draw.line((left + 1, 11, left + 1, 35), fill="#56798a")
            draw.line((left + 2, 33, right - 1, 33), fill="#304d5e")
        else:
            draw.polygon([(left, 10), (right, 10), (right - 3, 14), (right - 5, 13), (left, 21)], fill="#344f5b")
            draw.line([(left, 20), (right - 5, 13), (right - 3, 14), (right, 10)], fill="#688590")
            draw.polygon([(left, 37), (left, 30), (left + 5, 34), (left + 8, 32), (right, 37)], fill="#294451")
            draw.line([(left, 30), (left + 5, 34), (left + 8, 32)], fill="#527583")
    if frame >= 14:
        draw.ellipse((41, 12, 45, 16), fill="#9dbac8")
        draw.line((31, 9, 31, 38), fill="#735d4d", width=2)
        draw.line((15, 23, 48, 23), fill="#735d4d", width=2)
    else:
        draw.line((31, 9, 31, 18), fill="#735d4d", width=2)
        draw.line((32, 24, 31, 38), fill="#624f44", width=2)
        draw.line((15, 23, 25, 23), fill="#694f3f", width=2)
        draw.line((39, 22, 48, 23), fill="#694f3f", width=2)
    draw.rectangle((9, 40, 54, 43), fill="#5b4b42", outline="#3a3435")
    draw.line((10, 40, 53, 40), fill="#8c7460")
    if frame < 15:
        draw.polygon([(9, 6), (14, 6), (13, 12), (14, 17), (11, 15), (10, 19), (9, 15)], fill="#465a63")
        draw.line((10, 7, 10, 14), fill="#667a80")
    else:
        hem = 11 + round(26 * (1 - shade_opening(frame)))
        draw.rectangle((16, 9, 47, hem), fill="#777866", outline="#515546")
        draw.line((17, 11, 46, 11), fill="#8b8b73")
        for y in range(14, hem - 1, 4):
            draw.line((18, y, 46, y), fill="#707361")
        draw.line((16, hem, 47, hem), fill="#aaa288", width=2)
        draw.line((15, 8, 48, 8), fill="#564e42", width=2)
        draw.line((45, 10, 45, 30), fill="#aaa186")
        draw.point((45, 30), fill="#c4b698")
        draw.line((7, 5, 56, 5), fill="#685045", width=2)
        draw.point((6, 5), fill="#9b7d60")
        draw.point((57, 5), fill="#9b7d60")

        widths = (24, 22, 20, 17, 14, 11, 9, 7, 7)
        width = widths[min(max(frame - 21, 0), len(widths) - 1)]
        panel = curtain_panel(width)
        for right, start in ((False, 15), (True, 17)):
            height = min(33, max(0, (frame - start) * 9))
            if not height:
                continue
            cloth = panel.crop((0, 0, width, height))
            if right:
                cloth = cloth.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
            img.alpha_composite(cloth, (56 - width if right else 8, 6))
        draw = ImageDraw.Draw(img)
        if frame >= 28:
            draw.line((8, 28, 14, 28), fill="#9b866a")
            draw.line((49, 28, 55, 28), fill="#9b866a")
    for i, (y, sway, release) in enumerate(((10, 5, 2), (25, -5, 4), (32, 3, 7))):
        age = frame - release
        if age >= 3:
            continue
        dx = max(0, age + 1) * (4 if i != 1 else -4)
        dy = max(0, age + 1) * 2
        left, right, lift = 3 + dx, 60 + dx, y + dy
        draw.line((left, lift + 6, right, lift + sway + 6), fill=(20, 18, 24, 150), width=3)
        wood(draw, [(left, lift), (right, lift + sway), (right, lift + sway + 6), (left, lift + 6)],
             (left + 1, lift, right - 1, lift + sway), shade="#6d543f")
        draw.line((left + 4, lift + 3, right - 5, lift + sway + 3), fill="#503d32")
        draw.point((left + 3, lift + 2), fill="#29262a")
        draw.point((right - 3, lift + sway + 4), fill="#29262a")
    if frame < 10:
        dust(draw, 29, 21, frame - 2, 91, 8)
        dust(draw, 38, 36, frame - 7, 112, 7)
    return img
