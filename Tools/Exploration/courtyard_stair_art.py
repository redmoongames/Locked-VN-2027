"""Draw both floor views of the courtyard's side-on stair flights."""

from PIL import Image, ImageDraw, ImageColor


WIDTH, HEIGHT = 112, 80
LANDING, STEPS, STEP_HEIGHT = 16, 8, 3
BACK, FRONT = 20, 58
TOP, BOTTOM = -32, 96
PITCH = (WIDTH - 2 * LANDING) // STEPS
ROOT = "Architecture/attic_stairs"

MATERIALS = {
    "walnut": ("#805d49", "#ba8b64", "#4e3430", "#231a21", "#865644", "#d2a779"),
    "stone": ("#686b73", "#a5a8a4", "#45454e", "#1c1d28", "#494952", "#93958d"),
}


def sprite_paths(material, ascending):
    name = f"{ROOT}/{material}_{'up' if ascending else 'down'}"
    return f"{name}.png", f"{name}_rail.png"


def shade(color, delta):
    return tuple(max(0, min(255, component + delta)) for component in ImageColor.getrgb(color))


def flight(material, ascending):
    tread, nosing, riser, dark, rail, trim = MATERIALS[material]
    base = Image.new("RGBA", (WIDTH, BOTTOM-TOP))
    foreground = Image.new("RGBA", base.size)
    draw = ImageDraw.Draw(base)

    def rect(painter, x1, y1, x2, y2, color):
        painter.rectangle((x1, y1-TOP, x2, y2-TOP), fill=color)

    def poly(painter, points, color):
        painter.polygon([(x, y-TOP) for x, y in points], fill=color)

    def line(painter, points, color, width=1):
        painter.line([(x, y-TOP) for x, y in points], fill=color, width=width)

    def profile(step):
        return (step - STEPS * ascending) * STEP_HEIGHT

    edges = [0, *(LANDING + PITCH//2 + i*PITCH for i in range(STEPS)), WIDTH]
    if ascending:
        # A stepped stringer sits above a plinth and casts a shadow onto the room floor.
        rect(draw, 1, 23, WIDTH-1, 64, shade(dark, -5))
        silhouette = [(0, FRONT + profile(0))]
        for i, edge in enumerate(edges[1:-1]):
            silhouette.extend([(edge, FRONT + profile(i)), (edge, FRONT + profile(i+1))])
        silhouette.extend([(WIDTH-1, FRONT), (WIDTH-1, 61), (0, 61)])
        poly(draw, silhouette, shade(riser, -15))
        for x in range(3, WIDTH-2, 13):
            y = FRONT + profile(sum(edge <= x for edge in edges[1:-1])) + 4
            if y < 59:
                rect(draw, x, y, x+8, 59, shade(riser, -6))
                line(draw, [(x, y), (x, 59)], shade(dark, 3))
        line(draw, [(0, 60), (WIDTH-1, 60)], shade(rail, -13))
    else:
        # The opening is cut out of the landing, with a far wall and a dark lower end.
        poly(draw, [(LANDING-2, BACK-5), (WIDTH-3, BACK-5), (WIDTH-1, BACK-3),
                    (WIDTH-1, FRONT+27), (WIDTH-5, FRONT+30), (LANDING-2, FRONT+30)],
             shade(dark, -10))
        poly(draw, [(LANDING, BACK-3), (WIDTH-1, BACK-3), (WIDTH-1, BACK+24),
                    (LANDING, BACK+2)], shade(riser, -5))
        line(draw, [(LANDING-2, BACK-5), (WIDTH-1, BACK-5)], shade(trim, -36), 2)
        line(draw, [(WIDTH-2, BACK-4), (WIDTH-2, FRONT+26)], shade(riser, -18), 2)

    for step, (left, end) in enumerate(zip(edges, edges[1:])):
        offset = profile(step)
        top, bottom = BACK+offset, FRONT+offset
        light = (step % 3 - 1) * 3 - (0 if ascending else 5 * step)
        color = shade(tread, light)
        rect(draw, left, top, end-1, bottom, color)
        line(draw, [(left, top), (end-1, top)], shade(tread, light-20), 2)
        if step:
            # The vertical face and the bright nosing belong to the same height break.
            rect(draw, left-2, top-STEP_HEIGHT, left-1, bottom, shade(riser, light))
            line(draw, [(left-3, top-STEP_HEIGHT), (left-3, bottom-STEP_HEIGHT)], shade(nosing, light))
        if material == "walnut":
            for y in range(top+4+step%3, bottom-2, 5):
                line(draw, [(left+2, y), (end-3, y)], shade(tread, light-10))
            if 0 < step < STEPS:
                rect(draw, left, 31+offset, end-1, 47+offset, shade("#733b47", light))
                for y in (32, 46):
                    line(draw, [(left, y+offset), (end-1, y+offset)], shade("#b38465", light-8))
                line(draw, [(left, 39+offset), (left+2, 37+offset), (left+4, 39+offset),
                            (left+2, 41+offset), (left, 39+offset)], shade("#a25b60", light))
                if step != STEPS-1:
                    line(draw, [(end-3, 32+offset), (end-3, 46+offset)], shade("#ac6663", light))
                    line(draw, [(end-2, 33+offset), (end-2, 46+offset)], shade("#502b38", light))
        else:
            seam = 32 + (step * 7) % 17 + offset
            line(draw, [(left+1, seam), (end-2, seam)], shade(tread, light-16))
            line(draw, [(left+2, seam+2), (min(end-2, left+5), seam+2)], shade(tread, light+12))
            draw.point((left+3, top+7+(step*11)%23-TOP), fill=shade(tread, light+13))
        line(draw, [(left, bottom), (end-1, bottom)], shade(riser, light-11), 2)

    # Terminal portal at the far end. Its lintel stays behind the actor, with
    # the near jamb drawn in the same foreground pass as the near railing.
    end = 0 if ascending else WIDTH-1
    end_step = 0 if ascending else STEPS
    offset = profile(end_step)
    a, b = (0, 12) if ascending else (WIDTH-9, WIDTH-1)
    if ascending:
        poly(draw, [(a, BACK+offset-12), (b, BACK+offset-12), (b, BACK+offset+2),
                    (a, BACK+offset+11)], shade(dark, -8))
    else:
        poly(draw, [(a, BACK+offset-1), (b, BACK+offset-8), (b, FRONT+offset+1),
                    (a, FRONT+offset-2)], shade(dark, -5))

    near = ImageDraw.Draw(foreground)
    if not ascending:
        # A horizontal floor lip frames the shaft in front of the sloping handrail.
        lip = FRONT+24
        poly(near, [(LANDING-2, lip+1), (WIDTH-1, lip+1), (WIDTH-5, lip+6),
                    (LANDING-2, lip+6)], shade(dark, -2))
        line(near, [(LANDING-2, lip), (WIDTH-2, lip)], shade(trim, -48), 2)
    for painter, side in ((draw, BACK), (near, FRONT)):
        posts = [3, 18, 38, 58, 78, 98, 108]
        if material == "stone":
            posts = [3, 18, 28, 38, 48, 58, 68, 78, 88, 98, 108]
        tops = []
        for i, x in enumerate(posts):
            step = sum(edge <= x for edge in edges[1:-1])
            ground = side + profile(step)
            top = ground - (14 if material == "walnut" else 16)
            light = 0 if ascending else -3 * step
            thick = 2 if material == "walnut" or i in (0, len(posts)-1) else 1
            rect(painter, x-thick, top, x+thick, ground+1, shade(dark, light))
            rect(painter, x-thick+1, top-1, x, ground-1, shade(rail, light))
            if material == "walnut" or i in (0, len(posts)-1):
                rect(painter, x-2, top-2, x+2, top, shade(trim, light-11))
            tops.append((x, top))
        for start, finish in zip(tops, tops[1:]):
            light = 0 if ascending else -min(22, start[0]//4)
            line(painter, [(start[0], start[1]+1), (finish[0], finish[1]+1)], shade(dark, light), 5)
            line(painter, [start, finish], shade(rail, light), 3)
            line(painter, [(start[0], start[1]-1), (finish[0], finish[1]-1)], shade(trim, light-13))
        rect(painter, max(0, end-2), side+offset-15, min(WIDTH-1, end+2),
             side+offset+2, shade(dark, -4))

    # The sign sits on the far-side entry post, clear of the walking lane.
    sign_x = WIDTH-19 if ascending else 4
    sign_y = BACK-26
    rect(draw, sign_x, sign_y, sign_x+14, sign_y+10, dark)
    rect(draw, sign_x+1, sign_y+1, sign_x+13, sign_y+9, shade(rail, -12))
    up = [(3, 5), (5, 3), (7, 5)]
    arrow = up if ascending else [(x, 10-y) for x, y in up]
    number = [(9, 3), (11, 3), (11, 5), (9, 7), (11, 7)] if ascending else [(9, 4), (10, 3), (10, 7)]
    for marks in (arrow, [(5, 4), (5, 7)], number):
        line(draw, [(sign_x+x, sign_y+y) for x, y in marks], "#f2d8ab")
    return base, foreground


def stair_sprites():
    sprites = {}
    for material in MATERIALS:
        for ascending in (True, False):
            sprites.update(zip(sprite_paths(material, ascending), flight(material, ascending)))
    return sprites


def central_stair(columns, rows, ascending):
    """Draw the central ashlar stair in its north–south orientation."""
    w, h = columns * 16, rows * 16
    image = Image.new("RGBA", (w, h))
    draw = ImageDraw.Draw(image)
    tread, nosing, riser, dark, rail, trim = MATERIALS["stone"]
    draw.rectangle((0, 0, w - 1, h - 1), fill=dark)
    for y in range(0, h, 8):
        i = y // 8
        shade_step = i % 3 * 3 - (0 if ascending else i * 2)
        draw.rectangle((7, y, w - 8, y + 6), fill=shade(tread, shade_step))
        draw.line((7, y + 6, w - 8, y + 6), fill=shade(riser, shade_step))
        draw.line((7, y + 7, w - 8, y + 7), fill=shade(nosing, shade_step - 14))
        joint = w // 3 + (i % 3) * 13
        draw.line((joint, y + 1, joint, y + 5), fill=shade(tread, shade_step - 12))
    for x in (2, w - 5):
        draw.rectangle((x, 0, x + 3, h - 1), fill=rail)
        draw.line((x, 0, x, h - 1), fill=trim)
        for y in range(3, h, 16):
            draw.rectangle((x - 1, y - 2, x + 4, y + 2), fill=dark)
            draw.line((x - 1, y - 2, x + 4, y - 2), fill=trim)
    return image
