"""Generate repeatable 16 px rug pieces from the four mansion carpet designs."""

from dataclasses import dataclass

from PIL import Image, ImageColor, ImageDraw

TILE = 16
NORTH, EAST, SOUTH, WEST = 1, 2, 4, 8
ALL_EDGES = NORTH | EAST | SOUTH | WEST
COLUMNS = 8
ROWS_PER_STYLE = 3

# Each swatch starts with a nine-slice in columns 0–2.
PARTS = (
    (NORTH | WEST, 0, "Верхний левый угол"),
    (NORTH, 0, "Верхний край"),
    (NORTH | EAST, 0, "Верхний правый угол"),
    (0, 1, "Центр 2"),
    (0, 2, "Центр 3"),
    (0, 3, "Центр 4"),
    (NORTH | SOUTH, 0, "Узкая горизонтальная секция"),
    (ALL_EDGES, 0, "Коврик в одну клетку"),
    (WEST, 0, "Левый край"),
    (0, 0, "Центр 1"),
    (EAST, 0, "Правый край"),
    (EAST | WEST, 0, "Узкая вертикальная секция"),
    (NORTH | EAST | WEST, 0, "Верх узкой дорожки"),
    (SOUTH | EAST | WEST, 0, "Низ узкой дорожки"),
    (NORTH | SOUTH | WEST, 0, "Левый торец узкой дорожки"),
    (NORTH | SOUTH | EAST, 0, "Правый торец узкой дорожки"),
    (SOUTH | WEST, 0, "Нижний левый угол"),
    (SOUTH, 0, "Нижний край"),
    (SOUTH | EAST, 0, "Нижний правый угол"),
)
PART_IDS = {(edges, variant): i for i, (edges, variant, _) in enumerate(PARTS)}


@dataclass(frozen=True)
class RugStyle:
    outline: str
    rail: str
    trim: str
    accent: str
    motif: str


STYLES = {
    "entry_mat": RugStyle("#32262a", "#64483b", "#9d7953", "#ba9669", "fringe"),
    "dining_rug": RugStyle("#30212a", "#68404a", "#986e58", "#b58b64", "scroll"),
    "bedside_rug": RugStyle("#192d34", "#35545a", "#6f8883", "#979979", "stitch"),
    "archive_runner": RugStyle("#302938", "#554956", "#726575", "#a195a0", "flower"),
}
DIAMOND = ((0, -3), (-1, -2), (1, -2), (-2, -1), (2, -1), (-3, 0), (3, 0),
           (-2, 1), (2, 1), (-1, 2), (1, 2), (0, 3), (0, 0))
CENTER_MOTIFS = {
    "fringe": (
        ((-3, -3), (-3, -2), (-3, -1), (-3, 0), (-2, -1), (4, 3)),
        ((1, -4), (1, -3), (2, -3), (2, -2), (-4, 3), (-4, 4), (-3, 4)),
        ((-2, 2), (-2, 3), (-1, 1), (-1, 2), (0, 2), (3, -3), (3, -2)),
    ),
    "scroll": (
        DIAMOND,
        ((-3, -1), (-2, -2), (-1, -1), (0, 0), (1, -1), (2, -2), (3, -1), (0, 1)),
        ((-3, 2), (-2, 2), (-1, 3), (1, -3), (2, -2), (3, -2)),
    ),
    "stitch": (
        ((-4, -2), (-3, -2), (-2, -2), (2, 4), (3, 4)),
        ((-3, 3), (-3, 4), (1, -3), (2, -3), (3, -3), (3, -2)),
        ((-3, 0), (-2, 1), (-1, 1), (0, 0), (1, -1), (2, -1), (3, 0)),
    ),
    "flower": (
        DIAMOND,
        ((0, -3), (-1, -2), (1, -2), (-2, 0), (0, 0), (2, 0), (-1, 2), (1, 2), (0, 3)),
        ((-3, 2), (-2, 1), (-1, 0), (-1, -1), (0, 0), (1, 1), (2, 0), (3, -1)),
    ),
}


def make_texture(source):
    """Use a mirrored patch from the original textile so adjacent tiles share edges."""
    start_x = (source.width - 16) // 2
    start_y = (source.height - 16) // 2
    patch = source.crop((start_x, start_y, start_x + 16, start_y + 16))
    samples = [pixel[:3] for pixel in patch.getdata() if pixel[3]]
    colours = [sorted(pixel[channel] for pixel in samples) for channel in range(3)]
    middle = tuple(values[len(samples) // 2] for values in colours)
    patch = patch.resize((8, 8), Image.Resampling.BOX)
    pixels = []
    for y in range(TILE):
        for x in range(TILE):
            r, g, b, a = patch.getpixel((min(x, 15 - x), min(y, 15 - y)))
            rgb = tuple((channel + 3 * mean) // 4 for channel, mean in zip((r, g, b), middle)) if a else middle
            pixels.append((*rgb, 255))
    texture = Image.new("RGBA", (TILE, TILE))
    texture.putdata(pixels)
    return texture


def draw_centre(texture, style, variant):
    if not variant:
        return
    draw = ImageDraw.Draw(texture)
    accent = ImageColor.getrgb(style.accent)

    strength = 2 if style.motif == "flower" and variant <= 2 else 1
    for dx, dy in CENTER_MOTIFS[style.motif][variant - 1]:
        x, y = 8 + dx, 8 + dy
        base = texture.getpixel((x, y))
        weighted = ((base[i] * (4 - strength) + accent[i] * strength) // 4 for i in range(3))
        draw.point((x, y), fill=(*weighted, 255))


def draw_tile(texture, style, outside, variant):
    image = texture.copy()
    if not outside:
        draw_centre(image, style, variant)
        return image

    outline, rail, trim, accent = (
        ImageColor.getrgb(value) + (255,) for value in (style.outline, style.rail, style.trim, style.accent)
    )
    for y in range(TILE):
        for x in range(TILE):
            horizontal = min(x if outside & WEST else TILE, 15 - x if outside & EAST else TILE)
            vertical = min(y if outside & NORTH else TILE, 15 - y if outside & SOUTH else TILE)
            nearest = min(horizontal, vertical)
            if nearest > 5:
                continue
            if style.motif == "fringe" and vertical < 3 and horizontal >= 3:
                # The short edges of the hall runner have short, regular tassels.
                fringe = accent if x % 4 in (1, 2) else (0, 0, 0, 0)
                image.putpixel((x, y), rail if vertical == 2 else fringe)
            elif nearest == 0 or horizontal + vertical <= 3:
                image.putpixel((x, y), (0, 0, 0, 0))
            elif nearest == 1 or horizontal + vertical <= 5:
                image.putpixel((x, y), outline)
            elif nearest in (2, 3):
                image.putpixel((x, y), rail)
            elif nearest == 4:
                image.putpixel((x, y), trim)
            elif style.motif in ("scroll", "stitch"):
                axis = y if horizontal < vertical else x
                if axis % 8 in (2, 3, 4):
                    image.putpixel((x, y), accent)

    if style.motif == "flower" and outside in (EAST, WEST, EAST | WEST):
        # A small woven element remains visible even in a two-tile runner.
        x = 10 if outside == WEST else 5 if outside == EAST else 8
        draw = ImageDraw.Draw(image)
        draw.point([(x, 6), (x - 1, 7), (x, 8), (x + 1, 7), (x, 9)], fill=trim)
    return image


def build_tileset(rugs, sprites, views):
    """Return artwork, Tiled metadata, and the local tile offset of each rug."""
    image = Image.new("RGBA", (COLUMNS * TILE, len(rugs) * ROWS_PER_STYLE * TILE))
    tiles = []
    sets = []
    offsets = {}
    for index, rug in enumerate(rugs):
        key = rug["id"]
        style = STYLES[key]
        offset = index * COLUMNS * ROWS_PER_STYLE
        offsets[key] = offset
        x, y, w, h = views[key]["front"]
        texture = make_texture(sprites.crop((x, y, x + w, y + h)))
        terrain_tiles = []
        for slot, (outside, variant, label) in enumerate(PARTS):
            tile_id = offset + slot
            image.paste(draw_tile(texture, style, outside, variant),
                        ((tile_id % COLUMNS) * TILE, (tile_id // COLUMNS) * TILE))
            tiles.append({
                "id": tile_id,
                "properties": [
                    {"name": "Ковёр", "type": "string", "value": rug["name"]},
                    {"name": "Секция", "type": "string", "value": label},
                ],
            })
            if outside != ALL_EDGES:  # Tiled reserves the empty Wang ID.
                wang = [value for edge in (NORTH, EAST, SOUTH, WEST)
                        for value in (int(not outside & edge), 0)]
                terrain_tiles.append({"tileid": tile_id, "wangid": wang})
        centre = offset + PART_IDS[(0, 0)]
        sets.append({
            "name": rug["name"], "type": "edge", "tile": centre,
            "colors": [{"name": rug["name"], "color": style.trim, "probability": 1, "tile": centre}],
            "wangtiles": terrain_tiles,
        })
    metadata = {
        "tiles": tiles, "wangsets": sets, "version": "1.10",
        "transformations": {"hflip": False, "vflip": False, "rotate": False, "preferuntransformed": True},
    }
    return image, metadata, offsets


def rectangle_tile_ids(offset, width, height):
    """Yield the atlas IDs for a rug footprint, including single-tile strips."""
    for y in range(height):
        for x in range(width):
            outside = ((NORTH if y == 0 else 0) | (SOUTH if y == height - 1 else 0)
                       | (WEST if x == 0 else 0) | (EAST if x == width - 1 else 0))
            pattern = x * 73856093 ^ y * 19349663
            variant = 0 if outside else (pattern ^ (pattern >> 7)) % 4
            yield x, y, offset + PART_IDS[(outside, variant)]
