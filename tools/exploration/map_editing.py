"""Editable detail overrides and the browser plan generated from the game map."""

import hashlib
import json
import math
import re
import sys


MAPS = ("mansion_courtyard_320", "mansion_courtyard_attic_320")
DETAIL_FORMAT = "locked-location-details"
WALL_MOUNTS_PROPERTY = "vz_wall_mount_cells"
WALL_TYPES = {
    "wall_top": ("#23334f", "Верх стены"),
    "wall_mountable": ("#969696", "Стена с креплением"),
    "wall_unmountable": ("#52708e", "Стена без крепления"),
}
FLOOR_COLORS = {
    "yard": "#bed6b9",
    "yard_path": "#eedebc",
    "cemetery": "#c9ccb8",
    "workshop": "#efc3d6",
}
MATERIALS = {
    "archive": ("#b8a892", "Архив"),
    "attic": ("#d8ae6f", "Чердачные доски"),
    "bedroom": ("#c5a5cc", "Пол спальни"),
    "cabin": ("#bf896f", "Доски сторожки"),
    "clinical": ("#aed8da", "Клиническая плитка"),
    "darkroom": ("#b7798b", "Пол фотолаборатории"),
    "electrical_aux": ("#8192a3", "Пол электрощитовой"),
    "electrical_main": ("#829d7d", "Пол электроцеха"),
    "greenhouse": ("#a6c381", "Плитка оранжереи"),
    "greenhouse_concept_water": ("#95cfa6", "Пол оранжереи"),
    "hall": ("#ecd091", "Пол холла"),
    "hoshi_kitchen": ("#dcafaa", "Пол кухни Хоши"),
    "kitchen": ("#dda482", "Кухонная плитка"),
    "mari_room": ("#bc90a1", "Пол комнаты Мари"),
    "parlor": ("#99b6d6", "Паркет гостиной"),
    "tunnel": ("#a09986", "Пол подземелья"),
}
ROOM_FLOORS = {
    "hall": "Холл",
    "hoshi_kitchen": "Кухня",
    "archive": "Склады",
    "clinical": "Медцентр",
    "parlor": "Гостиная",
    "greenhouse_concept_water": "Зимний сад",
    "mari_room": "Комната Мари",
    "bedroom": "Комната Хоши",
    "cabin": "Дом Альпины",
}
OLD_ROOM_FLOORS = {
    "attic": "hall",
    "darkroom": "archive",
    "electrical_aux": "hoshi_kitchen",
    "electrical_main": "hall",
    "greenhouse": "greenhouse_concept_water",
    "kitchen": "hoshi_kitchen",
    "tunnel": "archive",
}
DOOR_COLORS = {0: "#ffffff", 1: "#9aff00", 2: "#305cff", 3: "#ff00ad", "story": "#ff8544"}


def stable_id(namespace, value):
    encoded = json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode()
    return f"{namespace}/{hashlib.sha256(encoded).hexdigest()[:20]}"


def properties(obj):
    return {entry["name"]: entry["value"] for entry in obj.get("properties", [])}


def tag(obj, identifier, kind):
    obj.setdefault("properties", []).extend([
        {"name": "vz_detail_id", "type": "string", "value": identifier},
        {"name": "vz_detail_kind", "type": "string", "value": kind},
    ])
    obj["properties"].extend([
        {"name": "vz_detail_base_x", "type": "float", "value": obj["x"]},
        {"name": "vz_detail_base_y", "type": "float", "value": obj["y"]},
    ])


def shifted(obj, dx, dy):
    obj["x"] += dx
    obj["y"] += dy
    for prop in obj.get("properties", []):
        if prop["name"] in ("footprint_x", "wall_x"):
            prop["value"] += dx
        elif prop["name"] in ("footprint_y", "wall_y"):
            prop["value"] += dy


def fits(map_data, layers, obj, kind, dx, dy):
    x, y = obj["x"] + dx, obj["y"] + dy
    w, h = obj["width"], obj["height"]
    width, height, size = (map_data[key] for key in ("width", "height", "tilewidth"))
    if kind == "light":
        return 0 <= x < width * size and 0 <= y < height * size
    if kind == "wall":
        point = properties(obj)
        x, y = point.get("wall_x", obj["x"]) + dx, point.get("wall_y", obj["y"]) + dy
        w, h = point.get("wall_width", w), point.get("wall_height", h)
    else:
        point = properties(obj)
        x = point.get("footprint_x", obj["x"] + w / 2) + dx
        y = point.get("footprint_y", obj["y"] + max(0, h - 1)) + dy
        w = point.get("footprint_width", 1 / size) * size
        h = point.get("footprint_depth", 1 / size) * size
    if not (0 <= x < x + w <= width * size and 0 <= y < y + h <= height * size):
        return False
    indices = [
        row * width + col
        for row in range(math.floor(y / size), math.ceil((y + h) / size))
        for col in range(math.floor(x / size), math.ceil((x + w) / size))
    ]
    walls = layers["walls"]["data"]
    if kind == "wall":
        mounts = properties(map_data).get(WALL_MOUNTS_PROPERTY)
        if isinstance(mounts, str) and len(mounts) == width * height:
            return any(mounts[i] == "1" for i in indices)
        return any(walls[i] for i in indices)
    floor = layers["floor"]["data"]
    return all(floor[i] and not walls[i] for i in indices)


def apply_details(path, map_data, *, atrium=False):
    if not path.is_file():
        return
    config = json.loads(path.read_bytes())
    if (config.get("format") != DETAIL_FORMAT or config.get("version") != 1
            or config.get("map") != path.name.removesuffix(".details.json")
            or not isinstance(config.get("changes"), dict)):
        raise ValueError(f"Invalid editor details in {path}")
    layers = {layer["name"]: layer for layer in map_data["layers"]}
    editable = {}
    linked = {}
    for name in ("props_depth", "lights", "collision", "entities"):
        for obj in layers[name]["objects"]:
            props = properties(obj)
            identifier = props.get("vz_detail_id")
            if not identifier:
                continue
            if name in ("collision", "entities"):
                linked.setdefault(identifier, []).append(obj)
            else:
                if identifier in editable:
                    raise ValueError(f"Duplicate editor ID {identifier}")
                editable[identifier] = (obj, props["vz_detail_kind"])
    for identifier, change in config["changes"].items():
        if identifier.startswith("atrium/") != atrium:
            continue
        if identifier not in editable:
            print(f"{path.name}: объект {identifier} отсутствует в новой карте, правка сохранена в JSON",
                  file=sys.stderr)
            continue
        obj, kind = editable[identifier]
        dx, dy = change.get("dx", 0), change.get("dy", 0)
        if any(type(n) not in (int, float) or not math.isfinite(n) for n in (dx, dy)):
            raise ValueError(f"Invalid editor offset for {identifier}")
        if dx or dy:
            if fits(map_data, layers, obj, kind, dx, dy):
                shifted(obj, dx, dy)
                for companion in linked.get(identifier, []):
                    shifted(companion, dx, dy)
            else:
                print(f"{path.name}: «{obj['name']}» не помещается на новом месте, смещение сохранено в JSON",
                      file=sys.stderr)
        if kind == "light":
            for prop in obj["properties"]:
                key = prop["name"]
                if key not in change or key not in ("radius", "intensity", "color"):
                    continue
                value = change[key]
                if key == "color":
                    valid = isinstance(value, str) and re.fullmatch(r"#[\da-fA-F]{6}", value)
                else:
                    valid = type(value) in (int, float) and math.isfinite(value) and value > 0
                if not valid:
                    raise ValueError(f"Invalid light {key} for {identifier}")
                prop["value"] = value


def abstract_floor(name, builder, map_data, pad):
    width, height = builder.width - 2 * pad, builder.height - 2 * pad
    floor = next(layer["data"] for layer in map_data["layers"] if layer["name"] == "floor")
    owners = ["", "#yard", *builder.plan["rooms"]]
    owner_index = {room: i for i, room in enumerate(owners)}
    pixels, regions = [], []
    for y in range(height):
        for x in range(width):
            room = builder.owner.get((x, y), "")
            regions.append(owner_index[room])
            if not floor[(y + pad) * builder.width + x + pad]:
                color = "#000000"
            elif room == "#yard":
                terrain = "yard_path" if (x, y) in builder.paving else (
                    "cemetery" if (x, y) in builder.cemetery_terrain else "yard")
                color = FLOOR_COLORS[terrain]
            else:
                material = builder.suite.rooms[room]["floor"] if room else ""
                color = MATERIALS.get(material, ("#bae0cf", ""))[0]
            if wall_type := builder.wall_types.get((x, y)):
                color = WALL_TYPES[wall_type][0]
            pixels.append(color)

    def paint(x, y, color):
        if 0 <= x < width and 0 <= y < height:
            pixels[y * width + x] = color

    doors = []
    for door in builder.plan.get("doors", []):
        axis, x, y = door["at"]
        length = door.get("length", 2)
        kind = "story" if door.get("story_condition") or door.get("unlock_after") else door.get("lock_level", 0)
        doors.append({"id": door["id"], "at": door["at"], "length": length, "type": kind})
        for step in range(length):
            if axis == "h":
                paint(x + step, y, DOOR_COLORS[kind])
                paint(x + step, y + 1, DOOR_COLORS[kind])
            else:
                paint(x - 1, y + step, DOOR_COLORS[kind])
    for stair in builder.plan.get("stairs", []):
        x, y, w, h = stair["at"]
        for row in range(y, y + h):
            for col in range(x, x + w):
                paint(col, row, "#b98542")
    yard = builder.plan.get("yard", {})
    for x, y in yard.get("altar", {}).get("ring", []):
        paint(x, y, "#ed2c42")
    for axis, x, y, length in yard.get("fences", []):
        for step in range(length):
            paint(x + (step if axis == "h" else 0), y + (step if axis == "v" else 0), "#702bb1")
    labels = []
    region_types = [{"id": "", "material": ""}, {"id": "#yard", "material": "yard"}]
    for room, parts in builder.plan["rooms"].items():
        details = builder.suite.rooms[room]
        region_types.append({"id": room, "material": details["floor"]})
        x, y, w, h = max(parts, key=lambda rect: rect[2] * rect[3])
        labels.append({"id": len(labels), "text": details["name"], "x": x + w / 2, "y": y + h / 2, "angle": 0})
    for label in yard.get("plan_labels", []):
        x, y = label["at"]
        labels.append({"id": len(labels), "text": label["text"], "x": x, "y": y, "angle": 0})
    return {"mapId": name, "floor": MAPS.index(name) + 1, "width": width, "height": height,
            "pixels": pixels, "labels": labels, "regions": regions, "regionTypes": region_types,
            "doors": doors, "tileSize": map_data["tilewidth"], "padding": pad}


def load_plan_snapshot(path):
    snapshot = json.loads(path.read_bytes())
    if snapshot.get("format") != "mansion-pixel-map" or snapshot.get("version") != 3:
        raise ValueError(f"Invalid abstract plan format in {path}")
    floors = snapshot["floors"]
    by_floor = {floor["floor"]: floor for floor in floors}
    if len(floors) != len(MAPS) or set(by_floor) != set(range(1, len(MAPS) + 1)):
        raise ValueError(f"Invalid floors in {path}")
    for floor in floors:
        if len(floor["pixels"]) != floor["width"] * floor["height"]:
            raise ValueError(f"Incomplete floor {floor['floor']} in {path}")
    return {name: by_floor[i] for i, name in enumerate(MAPS, 1)}


def browser_plan(floors):
    def palette(types):
        return [{"id": key, "color": color, "name": label} for key, (color, label) in types.items()]

    room_floors = {style: (MATERIALS[style][0], name) for style, name in ROOM_FLOORS.items()}
    plan = {
        "floors": floors,
        "wallTypes": palette(WALL_TYPES),
        "materials": palette(room_floors),
        "legacyFloorColors": {MATERIALS[old][0]: MATERIALS[new][0] for old, new in OLD_ROOM_FLOORS.items()},
    }
    encoded = json.dumps(plan, ensure_ascii=False, separators=(",", ":"))
    revision = hashlib.sha256(encoded.encode()).hexdigest()[:16]
    payload = json.dumps({"revision": revision, **plan}, ensure_ascii=False, separators=(",", ":"))
    return revision, f"window.lockedMansionPlan = {payload};\n".encode()
