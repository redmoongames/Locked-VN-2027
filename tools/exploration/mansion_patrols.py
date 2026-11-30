#!/usr/bin/env python3
"""Place the hall shadows and the basement guards in the new mansion."""

import json
from pathlib import Path


ROOMS = Path(__file__).resolve().parents[2] / "assets/exploration/rooms"

# Sprite, patrol endpoints at the feet, speed, phase, hits to knock down.
HALL_PATROLS = (
    ("crawler", 342, 386, 260, 30.0, 0.6, 0),
    ("two_headed", 272, 298, 289, 22.0, 5.7, 0),
    ("horned_beast", 350, 406, 340, 16.0, 2.6, 0),
    ("spider", 421, 480, 221, 24.0, 1.0, 0),
    ("lurker", 272, 319, 327, 13.0, 3.2, 0),
    ("wisp", 344, 388, 221, 16.0, 1.4, 0),
    ("antler_figure", 440, 482, 251, 12.0, 2.3, 0),
    ("bat", 405, 472, 289, 28.0, 0.4, 0),
    ("serpent", 470, 489, 330, 20.0, 1.6, 0),
    ("blob", 327, 364, 303, 12.0, 4.0, 0),
)


def properties(obj):
    return {entry["name"]: entry["value"] for entry in obj.get("properties", ())}


def overlaps(rect, other):
    x, y, w, h = rect
    ox, oy, ow, oh = other
    return x < ox + ow and x + w > ox and y < oy + oh and y + h > oy


def add_patrols(room, patrols=HALL_PATROLS):
    layers = {layer["name"]: layer for layer in room["layers"]}
    entities = layers["entities"]["objects"]
    old_ids = {obj["name"]: obj["id"] for obj in entities if properties(obj).get("mansion_patrol")}
    entities[:] = [obj for obj in entities if obj["name"] not in old_ids]
    obstacles = [(obj["x"], obj["y"], obj["width"], obj["height"])
                 for obj in layers["collision"]["objects"]]
    for obj in entities:
        props = properties(obj)
        if obj["type"] == "character" and obj["visible"] and props.get("solid", True):
            w, h = props.get("foot_width", 14), props.get("foot_height", 8)
            obstacles.append((obj["x"] + (obj["width"] - w) / 2,
                              obj["y"] + obj["height"] + props.get("foot_offset", 0) - h, w, h))

    next_id = room["nextobjectid"]
    for patrol in patrols:
        sprite, left, right, y, speed, phase, hits, *slot = patrol
        feet = (left - 6, y - 6, right - left + 12, 6)
        if any(overlaps(feet, obstacle) for obstacle in obstacles):
            raise ValueError(f"{sprite}: the patrol intersects a wall, furniture or a character")
        name = f"guard_{slot[0]}" if slot else f"shadow_{sprite}"
        props = dict(mansion_patrol=True, sprite=f"monsters/{sprite}.png", frame_width=64, frame_height=64,
                     frames=8, fps=5.0, foot_width=12, foot_height=6, foot_offset=-3, depth_offset=-3,
                     solid=False, patrol_min_x=left-16, patrol_max_x=right-16,
                     patrol_speed=speed, patrol_phase=phase)
        if hits:
            props.update(combat_hp=hits, sprite=f"monsters/{sprite}_corridor.png")
        else:
            props.update(fade_near=24.0, fade_far=72.0)
        if slot:
            props["dungeon_slot"] = slot[0]
        obj_id = old_ids.get(name)
        if obj_id is None:
            obj_id = next_id
            next_id += 1
        entities.append(dict(id=obj_id, name=name, type="character", x=left-16, y=y-29, width=32, height=32,
                             rotation=0, visible=True, properties=[
                                 {"name": key, "type": {bool: "bool", int: "int", float: "float", str: "string"}[type(value)],
                                  "value": value}
                                 for key, value in props.items()]))
    room["nextobjectid"] = next_id


if __name__ == "__main__":
    for layout in ("props", "hoshi_kitchen", "mari"):
        path = ROOMS / f"mansion_{layout}_320.tmj"
        room = json.loads(path.read_text())
        add_patrols(room)
        path.write_text(json.dumps(room, ensure_ascii=False, indent=2) + "\n")
