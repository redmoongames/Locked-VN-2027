"""Draw the native-pixel wall finishes and mounted objects."""

from PIL import Image, ImageDraw

from mari_wing_art import TILE, closet_web, hanging_photo_line, image
from repair_art import window_frame


def mirror(columns, broken):
    width = columns * TILE
    art, d = image((width, 2 * TILE))
    left, right = 2, width - 3
    d.rounded_rectangle((left, 1, right, 30), radius=5, fill="#453137", outline="#231e29")
    d.rounded_rectangle((left + 1, 2, right - 1, 28), radius=4, outline="#ad865d")
    d.rounded_rectangle((left + 2, 4, right - 2, 26), radius=3, fill="#718b93", outline="#59464c")
    glass_left, glass_right = left + 3, right - 3
    for start in range(glass_left, glass_right - 1, 7):
        reach = min(7, glass_right - start)
        d.line((start, 14, start + reach, 14 - reach), fill="#a2b3ad")
        d.line((start, 16, start + reach, 16 - reach), fill="#8c9fa1")
    d.line((glass_left, 24, glass_right, 24), fill="#526c7c")
    if broken:
        middle = width // 2
        shard = [(middle, 12), (glass_right, 8), (glass_right, 24),
                 (glass_right - 1, 25), (middle + 1, 25), (middle + 3, 21), (middle - 1, 17)]
        d.polygon(shard, fill=(0, 0, 0, 0))
        d.line([shard[-2], shard[-1], shard[0], shard[1]], fill="#cad0bc")
        d.line([(middle, 12), (middle - 2, 8), (middle - 1, 5)], fill="#3c465a")
        d.line([(middle - 1, 17), (middle - 4, 19), (glass_left, 19)], fill="#364b5c")
    return art


def pipe(columns, rows):
    width, height = columns * TILE, rows * TILE
    art, d = image((width, height))
    center = 8 if rows == 1 else 9
    d.rounded_rectangle((1, center - 3, width - 2, center + 3), radius=3,
                        fill="#454d55", outline="#26262e")
    d.line((4, center - 1, width - 5, center - 1), fill="#8d8c82")
    d.line((3, center + 2, width - 4, center + 2), fill="#56454a")
    if rows == 2:
        right = width - 7
        d.rounded_rectangle((right - 3, center - 3, right + 3, height - 2), radius=3,
                            fill="#454d55", outline="#26262e")
        d.line([(right - 1, height - 4), (right - 1, center + 1),
                (right - 3, center - 1), (right - 7, center - 1)], fill="#8d8c82")
        d.rectangle((right - 4, height - 9, right + 4, height - 6),
                    fill="#755e54", outline="#37303a")
    for x in (4, *(i*TILE for i in range(1, columns)), *([width - 7] if rows == 1 else [])):
        d.rectangle((x, center - 5, x + 3, center + 5), fill="#624e49", outline="#2e2933")
        d.line((x + 1, center - 4, x + 1, center + 3), fill="#9b826f")
    return art


def sconce(style):
    art, d = image((TILE, TILE))
    if style == "broken":
        d.rounded_rectangle((5, 10, 10, 14), radius=1, fill="#3f343e", outline="#2f2934")
        d.rectangle((6, 7, 9, 11), fill="#836f5e", outline="#554750")
        d.line((6, 9, 9, 9), fill="#b09b7d")
        d.polygon([(4, 5), (5, 2), (7, 4), (9, 3), (11, 5), (10, 6), (8, 8), (6, 7)],
                  fill="#687c81", outline="#434957")
        d.line([(4, 5), (5, 2), (7, 4), (9, 3)], fill="#9aaca4")
        d.line([(6, 7), (7, 5), (9, 6)], fill="#bf9e79")
        d.point((12, 3), fill="#9aaca4")
        return art
    d.ellipse((4, 5, 11, 15), fill="#523b3d", outline="#2f2630")
    d.line([(5, 11), (7, 13), (9, 11)], fill="#997055")
    if style == "passage":
        d.rectangle((4, 2, 11, 10), fill="#b7794c", outline="#382e35")
        d.rectangle((5, 3, 10, 8), fill="#e1ae6d")
        d.line((7, 3, 7, 8), fill="#8e604e")
        d.line((4, 9, 11, 9), fill="#845544")
    else:
        d.polygon([(4, 1), (11, 1), (13, 7), (10, 10), (5, 10), (2, 7)],
                  fill="#bb865a", outline="#604440")
        d.polygon([(5, 2), (10, 2), (11, 6), (10, 8), (5, 8), (4, 6)], fill="#f3d9a1")
        d.line((6, 8, 9, 8), fill="#ffebba")
    return art


def wall_coat_rack(columns):
    width = columns * TILE
    art, d = image((width, 2 * TILE))
    d.rounded_rectangle((1, 3, width - 2, 9), radius=2, fill="#6c4a40", outline="#2b222b")
    d.line((3, 4, width - 4, 4), fill="#a57557")
    for x in range(4, width - 2, 7):
        d.line([(x, 6), (x, 9), (x + 2, 10), (x + 2, 8)], fill="#aa8b65")
    for x, coat, fold in [(width // 2 - 2, "#45535d", "#617177")] + (
            [(width - 9, "#6e4850", "#95635c")] if columns == 2 else []):
        d.polygon([(x, 10), (x + 4, 12), (x + 6, 24), (x + 3, 25),
                   (x + 4, 30), (x - 4, 30), (x - 3, 25), (x - 6, 24), (x - 4, 12)],
                  fill=coat, outline="#2b2630")
        d.line([(x, 12), (x + 1, 18), (x + 1, 28)], fill=fold)
        d.line((x - 3, 16, x - 4, 23), fill=fold)
    return art


def investigation_notes():
    art, d = image((32, 32))
    notes = [(4, 5, 10, 11), (20, 3, 27, 8), (15, 13, 22, 18),
             (4, 20, 12, 26), (23, 23, 29, 29)]
    for left, top, right, bottom in notes:
        d.rectangle((left + 1, top + 1, right + 1, bottom + 1), fill="#322632")
        d.polygon([(left, top), (right, top + 1), (right - 1, bottom), (left, bottom - 1)],
                  fill="#baa181", outline="#786558")
        d.line((left + 2, top + 3, right - 2, top + 3), fill="#7c6c62")
    pins = [(left + 1, top + 1) for left, top, _, _ in notes]
    for first, last in ((0, 2), (1, 2), (2, 3), (2, 4), (0, 3)):
        d.line([pins[first], pins[last]], fill="#b35959")
    d.point(pins, fill="#e19878")
    return art


def round_window():
    art, d = image((32, 32))
    d.ellipse((2, 1, 29, 29), fill="#51404a", outline="#242333")
    d.ellipse((4, 3, 27, 27), fill="#a17c61", outline="#594555")
    d.ellipse((6, 5, 25, 25), fill="#394e67", outline="#49394b")
    d.line((10, 16, 18, 8), fill="#657f93")
    d.line((8, 18, 16, 10), fill="#506d89")
    d.line((15, 6, 15, 24), fill="#ad8c68", width=2)
    d.line((7, 15, 24, 15), fill="#99745e", width=2)
    d.rectangle((5, 28, 26, 30), fill="#62505a")
    return art


def repair_window(frame):
    art, _ = image((3*TILE, 2*TILE))
    window = window_frame(frame).resize((44, 32), Image.Resampling.NEAREST)
    art.alpha_composite(window, (2, 0))
    return art


def safelight(lit=True):
    art, d = image((2*TILE, TILE))
    d.line((15, 0, 15, 6), fill="#6b4c51")
    d.line((16, 0, 16, 6), fill="#302834")
    d.polygon([(12, 5), (19, 5), (24, 11), (22, 14), (9, 14), (7, 11)],
              fill="#642e40", outline="#342632")
    d.line((8, 11, 23, 11), fill="#a04852")
    d.rounded_rectangle((10, 12, 21, 14), radius=1, fill="#dd6b64" if lit else "#342632")
    return art


def ceiling_web(columns):
    art, _ = image((columns*TILE, 2*TILE if columns == 2 else TILE))
    web = closet_web((29, 21) if columns == 2 else (16, 15))
    if columns == 1:
        web = web.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    art.alpha_composite(web, ((art.width-web.width) if columns == 1 else 0, 0))
    return art


def masonry_tile(style, column, course):
    """Continue staggered mortar across a horizontal run of 16 px wall tiles."""
    art, d = image((TILE, TILE))
    mortar, tones, highlights = {
        "darkroom": ("#302530", ("#543642", "#5a3943", "#4d333f"), ("#68434c", "#745058")),
        "mari_window": ("#343f48", ("#4e5e67", "#53616a", "#465761"), ("#64727a", "#6a7880")),
    }[style]
    d.rectangle((0, 0, 15, 15), fill=mortar)
    for row in range(2):
        band = course * 2 + row
        y = row * 8
        joint = 11 if band % 2 else 3
        for piece, (left, right) in enumerate(((0, joint - 1), (joint + 1, 15))):
            tone = tones[(band + column + piece) % len(tones)]
            d.rectangle((left, y + 1, right, y + 7), fill=tone)
            d.line((left, y + 1, right, y + 1), fill=highlights[(column + piece + band) % 2])
            d.point((left + (right-left)//2, y + 5), fill=mortar)
    return art


def wall_objects():
    return {
        "mirror": ("Зеркало", {
            f"{columns}x2_{state}": [mirror(columns, state == "broken")]
            for columns in (1, 2) for state in ("intact", "broken")
        }),
        "pipe": ("Настенная труба", {
            f"{columns}x{rows}": [pipe(columns, rows)] for rows in (1, 2) for columns in (2, 3, 4)
        }),
        "sconce": ("Настенное бра", {"broken": [sconce("broken")], "lit": [sconce("lit")]}),
        "wall_coat_rack": ("Настенная вешалка", {
            f"{columns}x2": [wall_coat_rack(columns)] for columns in (1, 2)
        }),
        "investigation_notes": ("Записки с нитками", {"2x2": [investigation_notes()]}),
        "passage_lamp": ("Настенная лампа", {"lit": [sconce("passage")]}),
        "round_window": ("Круглое окно", {"2x2": [round_window()]}),
        "mari_window": ("Окно Мари", {"3x2": [repair_window(i) for i in range(40)]}),
    }


def hanging_objects():
    return {
        "photo_line": ("Полароиды на прищепках", {
            **{f"{columns}x1": [hanging_photo_line(columns)] for columns in (2, 3, 4, 6)},
            "6x1_double": [hanging_photo_line(6, double=True)],
        }),
        "safelight": ("Красный фонарь", {"2x1": [safelight()], "2x1_unlit": [safelight(lit=False)]}),
        "cobweb": ("Паутина", {"1x1": [ceiling_web(1)], "2x2": [ceiling_web(2)]}),
    }


def mount_metadata(category, key, variant, width, height, x, y):
    if category == "wall_object":
        return dict(mount="wall", wall_object_id=key, variant=variant,
                    wall_width=width//TILE, wall_height=height//TILE,
                    wall_x=x, wall_y=y, depth_offset=-height)
    return dict(mount="ceiling", hanging_object_id=key, variant=variant)
