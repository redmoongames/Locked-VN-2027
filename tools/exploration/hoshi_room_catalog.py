"""Adapt Hoshi's art pack to the furniture and wall-mount catalog."""

HOSHI_ROOM = "hoshi_room"


def hoshi_room_entries(catalog, category):
    entries = {}
    for key, entry in catalog[category].items():
        views = {
            facing: {
                "sprite": f"{HOSHI_ROOM}/{view['sprite']}",
                "size": view["size"],
                "footprint": view["footprint"] or view["cells"],
                "frames": 1,
            }
            for facing, view in entry["views"].items()
        }
        entries[f"{HOSHI_ROOM}_{key}"] = {
            "name": entry["name"],
            "solid": entry["blocks_movement"],
            "views": views,
        }
    return entries
