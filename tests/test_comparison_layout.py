#!/usr/bin/env python3
"""The three comparison maps must represent the same space and objects."""
import json
from fractions import Fraction
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ROOMS = ROOT / "assets/exploration/rooms"


def canonical(resolution):
    data = json.loads((ROOMS / f"mansion_compare_{resolution}.tmj").read_text())
    tile = data["tilewidth"]
    assert data["tileheight"] == tile
    assert Fraction(resolution, tile) == 20
    assert Fraction(resolution * 9, 16 * tile) == Fraction(45, 4)
    layers = []
    for layer in data["layers"]:
        objects = []
        for obj in layer.get("objects", []):
            geometry = tuple(Fraction(str(obj.get(key, 0))) / tile
                             for key in ("x", "y", "width", "height"))
            objects.append((obj["id"], obj.get("name"), geometry, obj.get("visible", True)))
        layers.append((layer["name"], layer["type"], layer.get("data"), objects))
    return (data["width"], data["height"], layers)


reference = canonical(320)
for resolution in (480, 640):
    assert canonical(resolution) == reference, f"{resolution}: layout differs from 320"
print("All three maps have the same field of view, layers and normalized object geometry")
