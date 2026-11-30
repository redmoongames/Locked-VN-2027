"""Native pixel artwork and placement data for the mansion's stairs."""

from PIL import Image, ImageDraw


# Sprite size, exit direction, material, destination map, landing spawn, and prompt.
FLIGHTS = {
    "hall_attic": (48, 64, -1, "wood", "mansion_attic_320", "from_hall", "На чердак"),
    "hall_basement": (40, 56, 1, "stone", "mansion_basement_320", "from_hall", "В подвал"),
    "attic_hall": (48, 56, 1, "wood", "mansion_props_320", "from_attic", "Спуск в холл"),
    "basement_hall": (48, 56, -1, "stone", "mansion_props_320", "from_basement", "Подъём в холл"),
}

MATERIALS = {
    "wood": ((91, 61, 58), (164, 112, 76), "#342637", "#704946", "#bd8961"),
    "stone": ((77, 95, 98), (127, 150, 143), "#222e39", "#47585f", "#96ac9d"),
}


def stair_sprite(width, height, direction, material):
    tread, rim, shadow, side, cap = MATERIALS[material]
    image = Image.new("RGBA", (width, height))
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, width - 1, height - 1), fill=shadow)
    for step in range(7):
        near = step / 6
        top = 7 + step * ((height - 7) // 7)
        bottom = top + (height - 7) // 7 - 1 if step < 6 else height - 1
        tone = 0.39 + 0.61 * near
        surface = tuple(round(channel * tone) for channel in tread)
        edge = tuple(round(channel * tone) for channel in rim)
        draw.rectangle((5, top, width - 6, bottom), fill=surface)
        draw.line((5, bottom - 1, width - 6, bottom - 1), fill=edge)
        for x in range(9 + step % 3, width - 6, 9):
            draw.line((x, top + 1, x + 3, top + 1), fill=tuple(c + 5 for c in surface))
    for x in (0, width - 7):
        draw.rectangle((x, 0, x + 6, height - 1), fill=shadow)
        draw.rectangle((x + 1, 0, x + 4, height - 1), fill=side)
        draw.line((x + 2, 1, x + 2, height - 3), fill=cap)
        for y in (1, height - 7):
            draw.rectangle((x, y, x + 6, y + 3), fill=side)
            draw.line((x + 1, y, x + 5, y), fill=cap)
    if direction > 0:
        image = image.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
    return image


def attic_window():
    image = Image.new("RGBA", (34, 30))
    draw = ImageDraw.Draw(image)
    draw.ellipse((1, 0, 32, 29), fill="#251f2d", outline="#694e53", width=2)
    draw.ellipse((5, 3, 28, 26), fill="#394a6c", outline="#a27963", width=2)
    draw.polygon(((8, 10), (16, 5), (24, 7), (15, 23), (8, 20)), fill="#647ba3")
    draw.point((22, 10), fill="#b2c5e0")
    draw.rectangle((16, 4, 17, 25), fill="#62484d")
    draw.rectangle((6, 14, 27, 15), fill="#62484d")
    draw.rectangle((4, 26, 29, 28), fill="#805f58")
    return image


def basement_boiler():
    image = Image.new("RGBA", (42, 44))
    draw = ImageDraw.Draw(image)
    draw.line(((0, 6), (19, 6), (19, 20)), fill="#242b37", width=7)
    draw.line(((0, 5), (18, 5), (18, 19)), fill="#5b6565", width=4)
    draw.line((30, 0, 30, 16), fill="#45343a", width=7)
    draw.line((29, 0, 29, 15), fill="#967165", width=2)
    draw.rounded_rectangle((7, 13, 38, 41), radius=5, fill="#263139", outline="#1c252c", width=2)
    draw.rounded_rectangle((9, 14, 36, 34), radius=4, fill="#49575b", outline="#5e6d68")
    draw.rectangle((11, 33, 35, 40), fill="#374145")
    draw.ellipse((16, 17, 26, 27), fill="#25292d", outline="#9a8872")
    draw.line((21, 22, 23, 19), fill="#d5bb93")
    draw.rectangle((15, 33, 30, 36), fill="#262631")
    draw.line((18, 34, 27, 34), fill="#b47955")
    draw.rectangle((9, 39, 13, 43), fill="#1d232d")
    draw.rectangle((33, 39, 37, 43), fill="#1d232d")
    return image


def basement_cistern():
    image = Image.new("RGBA", (48, 30))
    draw = ImageDraw.Draw(image)
    draw.ellipse((1, 4, 46, 28), fill="#263438", outline="#171f2a", width=2)
    draw.ellipse((1, 0, 46, 23), fill="#657a78", outline="#2f4449", width=2)
    draw.ellipse((6, 4, 41, 19), fill="#354d55", outline="#879d91")
    for x, y, length in ((11, 12, 12), (24, 9, 8), (24, 15, 11), (17, 16, 5)):
        draw.line((x, y, x + length, y), fill="#667e81")
    return image


def save_art(output):
    images = {"attic_window": attic_window(), "basement_boiler": basement_boiler(),
              "basement_cistern": basement_cistern()}
    for name, (width, height, direction, material, *_) in FLIGHTS.items():
        images[f"stairs_{name}"] = stair_sprite(width, height, direction, material)
    for name, image in images.items():
        image.save(output / f"{name}.png", optimize=True)
    return list(images.values())
