#!/usr/bin/env python3
"""Pack the three exported Hoshi layer bundles into game-resolution atlases."""

import argparse
import io
import json
from pathlib import Path
from itertools import groupby
from zipfile import ZipFile

from PIL import Image, ImageChops


SIZE = (480, 270)
PAGE_SIZE = 2048
EXPORT = "04-floor-level-"
DESTINATION = Path(__file__).resolve().parents[2] / "assets/exploration/story/hoshi-farewell"


def read_image(bundle, name):
    with Image.open(io.BytesIO(bundle.read(name))) as image:
        return image.convert("RGBA").resize(SIZE, Image.Resampling.NEAREST)


def cel_names(bundle, folder):
    return sorted(name for name in bundle.namelist() if name.startswith(folder + "/") and name.endswith(".png"))


def thin_corner_frames(frames):
    remaining = []
    for _, run in groupby(frames, key=lambda frame: frame["source"]):
        segment = list(run)
        for index, frame in enumerate(segment):
            # Keep each segment's authored target. The dropped steps become extra exposure on the preceding cel.
            if index % 2 == 0 or index == len(segment) - 1:
                remaining.append(frame.copy())
            else:
                remaining[-1]["ticks"] += frame["ticks"]
    return remaining


def pack(name, frames, destination):
    bounds = [image.getchannel("A").getbbox() for image in frames]
    bounds = [bound for bound in bounds if bound]
    crop = (min(b[0] for b in bounds), min(b[1] for b in bounds),
            max(b[2] for b in bounds), max(b[3] for b in bounds))
    x, y, right, bottom = crop
    width, height = right - x, bottom - y
    columns, rows = PAGE_SIZE // width, PAGE_SIZE // height
    per_page = columns * rows
    pages = []
    for start in range(0, len(frames), per_page):
        batch = frames[start:start + per_page]
        atlas = Image.new("RGBA", (min(columns, len(batch)) * width, ((len(batch) + columns - 1) // columns) * height))
        for index, frame in enumerate(batch):
            atlas.paste(frame.crop(crop), (index % columns * width, index // columns * height))
        filename = f"{name}-{len(pages) + 1:02}.png"
        atlas.save(destination / filename, optimize=True)
        pages.append(filename)
    return dict(bounds=[x, y, width, height], count=len(frames), columns=columns, per_page=per_page, pages=pages)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exports", type=Path, help="directory with the tentacle, corner finale, and blackout zip exports")
    parser.add_argument("--out", type=Path, default=DESTINATION)
    parser.add_argument("--original", action="store_true", help="rebuild the archival pack, including the blackout PNGs")
    args = parser.parse_args()
    if args.original and args.out.resolve() == DESTINATION:
        parser.error("--original needs an output directory outside the in-game pack")
    args.out.mkdir(parents=True, exist_ok=True)
    with (ZipFile(args.exports / (EXPORT + "tentacle-layers.zip")) as tentacle,
          ZipFile(args.exports / (EXPORT + "corner-finale-layers.zip")) as corner,
          ZipFile(args.exports / (EXPORT + "blackout-overlay.zip")) as blackout):
        timeline = json.loads(tentacle.read("timeline.json"))
        corners = json.loads(corner.read("timeline.json"))
        light = json.loads(blackout.read("timing.json"))
        room = read_image(tentacle, "room.png").convert("RGB")
        if room.tobytes() != read_image(corner, "room.png").convert("RGB").tobytes():
            raise ValueError("The corner spread needs the same room as the transformation.")
        if len({timeline["fps"], corners["fps"], light["fps"]}) != 1:
            raise ValueError("Hoshi’s layers need a common frame rate.")
        room.save(args.out / "room.png", optimize=True)
        actor = [read_image(tentacle, name) for name in cel_names(tentacle, "hoshi")]
        floor = [read_image(tentacle, name) for name in cel_names(tentacle, "floor-shadow")]
        corner_frames = corners["frames"] if args.original else thin_corner_frames(corners["frames"])
        spread = [read_image(corner, frame["file"]) for frame in corner_frames]
        overlay_names = cel_names(blackout, "light-overlay")
        ending = timeline["transformation"][-1]
        room_rgba = room.convert("RGBA")
        handoff = ImageChops.difference(Image.alpha_composite(room_rgba, floor[ending["floor"]]).convert("RGB"),
                                       Image.alpha_composite(room_rgba, spread[0]).convert("RGB"))
        if ending["actor"] is not None or handoff.getbbox():
            raise ValueError("The transformation and corner spread do not join at the same frame.")
        if (len(overlay_names) != light["frames"] or not overlay_names or
                read_image(blackout, overlay_names[-1]).getextrema() != ((0, 0), (0, 0), (0, 0), (255, 255))):
            raise ValueError("The light overlay must end on opaque black.")
        frame_layers = [("hoshi", actor), ("floor", floor), ("corners", spread)]
        if args.original:
            frame_layers.append(("blackout", [read_image(blackout, name) for name in overlay_names]))
        manifest = {
            "size": list(SIZE),
            "fps": timeline["fps"],
            "layers": {name: pack(name, frames, args.out) for name, frames in frame_layers},
            "idle": timeline["idle"],
            "transformation": timeline["transformation"],
            "corner_ticks": [frame["ticks"] for frame in corner_frames],
            # Stop on the first questioning pose and the last fully inked silhouette.
            "question_tick": 55,
            "silhouette_tick": 101,
        }
        if not args.original:
            manifest["blackout"] = {
                "ticks": light["frames"],
                "source_size": [light["width"], light["height"]],
                "exposure_beats": light["exposureBeats"],
            }
        (args.out / "timeline.json").write_text(json.dumps(manifest, indent=2) + "\n")


if __name__ == "__main__":
    main()
