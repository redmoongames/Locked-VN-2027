"""Draw two sets of 16-pixel electrical room finishes."""

from PIL import Image, ImageDraw

STYLES = {
    "electrical_main": ("#333432", "#484942", "#58594e", "#6e7061", "#785b42"),
    "electrical_aux": ("#232e35", "#37454b", "#46585d", "#5c7174", "#3e5a56"),
}
VARIANTS = ("plain", "worn", "stained", "chipped")


def electrical_tileset():
    atlas = Image.new("RGBA", (64, 96))
    tiles = []
    for zone, (name, colors) in enumerate(STYLES.items()):
        seam, dark, face, edge, stain = colors
        for part, label in enumerate(("floor", "wall_top", "wall_bottom")):
            for variant, mark in enumerate(VARIANTS):
                tile = Image.new("RGBA", (16, 16), seam)
                draw = ImageDraw.Draw(tile)
                if part == 0:
                    draw.rectangle((0, 0, 14, 14), fill=dark)
                    draw.line((0, 0, 14, 0), fill=face)
                    draw.line((0, 1, 0, 13), fill=face)
                    draw.point((2, 2), fill=face)
                elif part == 1:
                    draw.rectangle((0, 1, 15, 14), fill=face)
                    draw.line((0, 1, 15, 1), fill=edge)
                    draw.line((0, 13, 15, 13), fill=dark)
                    draw.line((15, 2, 15, 12), fill=dark)
                    draw.point((2, 3), fill=seam)
                else:
                    draw.rectangle((0, 0, 15, 10), fill=dark)
                    draw.line((0, 0, 15, 0), fill=face)
                    draw.line((15, 1, 15, 10), fill=seam)
                    draw.line((0, 12, 15, 12), fill=face)
                    draw.line((0, 13, 15, 13), fill=dark)
                if variant == 1:
                    draw.line(((4, 5), (7, 5), (7, 6), (9, 6)), fill=edge if part == 1 else face)
                elif variant == 2:
                    draw.line(((10, 4), (10, 8), (9, 9)), fill=stain)
                    draw.point((11, 6), fill=stain)
                elif variant == 3:
                    draw.line(((3, 10), (6, 10), (7, 9), (8, 9)), fill=seam)
                    draw.point((3, 11), fill=edge if part == 1 else face)
                row = zone * 3 + part
                atlas.paste(tile, (variant * 16, row * 16))
                tiles.append({"id": row * 4 + variant, "type": f"{name}_{label}", "properties": [
                    {"name": "material", "type": "string", "value": name},
                    {"name": "part", "type": "string", "value": label},
                    {"name": "variant", "type": "string", "value": mark},
                ]})
    return atlas, {"type": "tileset", "name": "Electrical rooms", "version": "1.10",
                   "tiledversion": "1.11.0", "tilewidth": 16, "tileheight": 16,
                   "tilecount": len(tiles), "columns": 4, "image": "terrain.png",
                   "imagewidth": atlas.width, "imageheight": atlas.height, "tiles": tiles}
