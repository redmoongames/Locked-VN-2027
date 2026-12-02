"""Pixel art for the three doorway widths and their removable locks."""

import math
import random

from PIL import Image, ImageDraw


LOCK_FRAMES = 9  # The first frame is the intact lock.


def paneled_doorway(width, opened=False):
    art = Image.new("RGBA", (width, 32))
    draw = ImageDraw.Draw(art)
    edge, frame, trim = "#30252b", "#67493f", "#b48767"
    wood, panel, grain = "#765146", "#936855", "#80584a"
    center = width // 2
    draw.rectangle((0, 0, width-1, 4), fill=edge)
    draw.line((1, 1, width-2, 1), fill=frame)
    draw.line((2, 2, width-3, 2), fill=trim)
    draw.line((2, 30, width-3, 30), fill=edge)
    draw.line((2, 31, width-3, 31), fill=frame)
    for x in (0, width-3):
        draw.rectangle((x, 3, x+2, 31), fill=frame, outline=edge)
        draw.line((x+1, 4, x+1, 28), fill=trim)
    if opened:
        draw.line((3, 5, width-4, 5), fill=frame)
        draw.line((3, 6, 3, 28), fill=wood)
        if width > 32:
            draw.line((width-4, 6, width-4, 28), fill=wood)
        return art

    leaves = [(3, width-4)] if width == 32 else [(3, center-1), (center, width-4)]
    for left, right in leaves:
        draw.rectangle((left, 4, right, 30), fill=wood, outline=edge)
        draw.line((left+1, 5, right-1, 5), fill=panel)
        inset = 4 if width == 64 else 2
        x0, x1 = left+inset, right-inset
        for top, bottom in ((6, 17), (22, 28)):
            if width == 64 and top == 6:
                draw.polygon(((x0, bottom), (x0, top+3), (x0+4, top), (x1-4, top),
                              (x1, top+3), (x1, bottom)), fill=edge)
                draw.line((x0+1, top+4, x0+4, top+1, x1-4, top+1, x1-1, top+4), fill=trim)
            else:
                draw.rectangle((x0, top, x1, bottom), fill=edge)
                draw.line((x0+1, top+1, x1-1, top+1), fill=trim)
            draw.rectangle((x0+1, top+5 if top == 6 else top+2, x1-1, bottom-1), fill=panel)
            draw.line((x0+2, bottom-2, x1-2, bottom-2), fill=grain)
        for y in (7, 24):
            hinge = left if left == 3 else right-2
            draw.line((hinge, y, hinge+2, y), fill=edge)
            draw.point((hinge+1, y), fill="#a98666")
    for x in ([width-8] if width == 32 else [center-4, center+2]):
        draw.line((x, 18, x, 21), fill=edge, width=2)
        draw.line((x, 19, x+1, 19), fill="#d0a76e")
    return art


def curve(start, bend, end, t):
    a = (1-t)**2
    b = 2*t*(1-t)
    c = t*t
    return tuple(round(a*s + b*m + c*e) for s, m, e in zip(start, bend, end))


def chain_lock(draw, width, frame):
    center = width // 2
    dark, iron, glint = "#292831", "#777980", "#b8b8b5"
    paths = (((3, 9), (center-2, 23), (width-4, 21)),
             ((3, 23), (center+2, 22), (width-4, 9)))
    links_per_chain = width // 4
    for index, (start, bend, end) in enumerate(paths):
        for link in range(links_per_chain+1):
            t = link / links_per_chain
            x, y = curve(start, bend, end, t)
            if frame:
                direction = -1 if t < .5 else 1
                x += direction * frame * (1 + (link + index) % 3) // 2
                y += frame*(frame-2)//2 + (link + index) % 4
                if frame > 3 and (link + index) % 5 < frame-3:
                    continue
            if link % 2:
                draw.line((x-2, y, x+2, y), fill=dark, width=3)
                draw.line((x-2, y-1, x+1, y-1), fill=iron if frame > 3 else glint)
            else:
                draw.ellipse((x-2, y-2, x+2, y+2), fill=dark)
                draw.ellipse((x-2, y-2, x+2, y+1), outline=iron)
                draw.line((x-1, y-2, x+1, y-2), fill=glint if frame < 4 else iron)
    brass, gold, shade = "#ae793d", "#e0b46e", "#62442e"
    if frame == 0:
        draw.rounded_rectangle((center-3, 11, center+3, 20), radius=3, outline=dark, width=2)
        draw.arc((center-2, 12, center+2, 19), 180, 350, fill=glint)
        draw.rounded_rectangle((center-5, 16, center+5, 25), radius=2, fill=brass, outline=dark)
        draw.line((center-3, 17, center+3, 17), fill=gold)
        draw.line((center-3, 24, center+3, 24), fill=shade)
        draw.ellipse((center-1, 19, center+1, 21), fill=dark)
        draw.point((center, 22), fill=dark)
    elif frame < 6:
        # Two pieces fall apart around the broken keyhole.
        y = 16 + frame*(frame-1)//2
        x = center - frame
        draw.polygon(((x-5, y), (x, y), (x-2, y+4), (x, y+8), (x-5, y+7)),
                     fill=brass, outline=dark)
        draw.line((x-4, y+1, x-2, y+1), fill=gold)
        x = center + frame
        draw.polygon(((x, y+2), (x+4, y), (x+5, y+6), (x+2, y+8), (x+1, y+6)),
                     fill=shade, outline=dark)
        draw.point((x+4, y+2), fill=gold)
    elif frame < 8:
        draw.line((center-2-frame, 30, center-frame, 30), fill=shade if frame == 7 else brass)
    if 1 <= frame <= 3:
        for dx, dy in ((-3, -4), (3, -4), (4, 1), (-4, 2)):
            draw.point((center+dx*frame, 17+dy*frame), fill=gold)


def shadow_lock(draw, width, frame):
    center = width // 2
    ink, shadow, vein, glow, light = "#1d142a", "#43274e", "#754f83", "#aa77af", "#e7bce0"
    tips = ((1, 7), (width-3, 5), (1, 26), (width-2, 27), (center+6, 3), (center-6, 30))
    bends = ((center-9, 3), (center+5, 6), (center-5, 17),
             (center+10, 28), (center+12, 12), (center-12, 27))
    heart = (center, 16)
    for index, (bend, end) in enumerate(zip(bends, tips)):
        reach = max(0, 1-frame*.18)
        if not reach:
            break
        steps = [curve(heart, bend, end, j/8*reach) for j in range(9)]
        for j in range(8):
            thickness = max(1, 6 - j//2 - frame//2)
            draw.line((*steps[j], *steps[j+1]), fill=ink, width=thickness)
        for j in range(1, 7):
            draw.line((*steps[j], *steps[j+1]), fill=shadow if j > 4 else vein)
        x, y = steps[5]
        draw.line((x, y, x+(-3 if index % 2 == 0 else 3), y+(4 if index % 3 == 0 else -4)),
                  fill=ink, width=2)

    if frame < 5:
        radius = 8 - frame
        draw.polygon(((center-radius-2, 16), (center-4, 10), (center+1, 9),
                      (center+5, 11), (center+radius+2, 16), (center+4, 22),
                      (center-1, 23), (center-6, 20)), fill=ink)
        eye = ((center-radius, 16), (center-3, 13+frame//2), (center+2, 12+frame//2),
               (center+radius, 15), (center+3, 19-frame//2), (center-3, 19-frame//2))
        draw.polygon(eye, fill=glow, outline=vein)
        draw.line((center-1, 14+frame//3, center-1, 18-frame//3), fill=light)
        draw.line((center+1, 13+frame//2, center, 18-frame//2), fill=ink, width=2)
        draw.point((center-6+frame, 11), fill=glow)
        draw.point((center+5-frame, 21), fill=vein)

    if frame:
        rng = random.Random(width)
        for i in range(16):
            angle = rng.uniform(0, math.tau)
            speed = rng.uniform(.7, 2.8)
            if i >= (9-frame)*3:
                continue
            dx = math.cos(angle) * (4 + frame*speed)
            dy = math.sin(angle) * (4 + frame*speed*.6) - frame//3
            x, y = round(center+dx), round(16+dy)
            color = (light if i % 4 == 0 else glow) if frame < 4 else (vein if i % 4 == 0 else shadow)
            draw.point((x, y), fill=color)
            if frame < 6 and i % 3 == 0:
                draw.point((x-1, y+1), fill=ink)


def lock_sheet(width, level):
    sheet = Image.new("RGBA", (width*LOCK_FRAMES, 32))
    paint = chain_lock if level == 1 else shadow_lock
    for frame in range(LOCK_FRAMES):
        sprite = Image.new("RGBA", (width, 32))
        paint(ImageDraw.Draw(sprite), width, frame)
        sheet.paste(sprite, (frame*width, 0))
    return sheet
