"""Expose the upstairs Mari art pack in the courtyard sprite catalog format."""

MARI_ROOM = "mari_room"
MARI_ROOM_PATH = "Locations/Mari-Room"


def mari_room_entries(catalog, category):
    entries = {}
    for key, entry in catalog.get(category, {}).items():
        views = {}
        for facing, view in entry["views"].items():
            views[facing] = {
                "sprite": f"{MARI_ROOM_PATH}/{view['sprite']}",
                "size": view["size_px"],
                "footprint": view.get("footprint_cells", view["size_cells"]),
                "frames": 1,
            }
        entries[f"{MARI_ROOM}_{key}"] = {"name": entry["name"], "solid": entry["solid"], "views": views}
    return entries
