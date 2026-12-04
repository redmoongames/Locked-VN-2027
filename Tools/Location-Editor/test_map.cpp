#include "map.h"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>

using namespace editor;

namespace {

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

bool wallBlocks(const Map& map, int i) {
    const float x = (i % map.width + .5f) * map.tile;
    const float y = (i / map.width + .5f) * map.tile;
    for (const auto& o : map.layer("collision").at("objects")) {
        if (o.value("type", "") != "wall") continue;
        const auto r = objectRect(o);
        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) return true;
    }
    return false;
}

void roundTrip(SDL_Renderer* renderer, const fs::path& input, const fs::path& output) {
    Map map(renderer, input);
    require(!map.materials.empty(), "No material inferred from existing courtyard walls");
    const auto original = map.snapshot();
    const auto walls = map.layer("walls").at("data").get<std::vector<int>>();
    const auto floor = map.layer("floor").at("data").get<std::vector<int>>();
    std::vector<bool> originalCollision(walls.size());
    for (int i = 0; i < int(walls.size()); ++i) originalCollision[i] = wallBlocks(map, i);
    int position = -1;
    for (int y = 1; position < 0 && y + 3 < map.height; ++y)
        for (int x = 1; position < 0 && x + 3 < map.width; ++x) {
            bool free = true;
            for (int dy = -1; dy <= 3; ++dy)
                for (int dx = -1; dx <= 3; ++dx) {
                    const int i = map.index(x + dx, y + dy);
                    free = free && floor[i] && !walls[i] && !originalCollision[i];
                }
            if (free) position = map.index(x, y);
        }
    require(position >= 0, "No free test area");

    const Wall material = map.materials.front();
    for (int i = position; i < position + 3; ++i)
        require(map.wall(i, material, false), "Contour failed to paint");
    map.finishWalls();
    const auto painted = map.layer("walls").at("data").get<std::vector<int>>();
    for (int i = 0; i < int(walls.size()); ++i) {
        const int fromStart = i - position;
        const bool changed = fromStart >= 0 && fromStart / map.width < 3 && fromStart % map.width < 3;
        if (!changed) {
            require(walls[i] == painted[i], "An unrelated wall tile changed");
            require(originalCollision[i] == wallBlocks(map, i), "An unrelated terrain collision changed");
            continue;
        }
        const int course = fromStart / map.width;
        require(painted[i] && (course == 0 || painted[i] == (course == 1 ? material.upper : material.lower)),
                "Wall did not draw as cap plus two rows");
        require(map.contourAt(i) == position + fromStart % map.width, "Wall face has no contour");
        require(wallBlocks(map, i), "Wall tile did not get a collision");
    }

    require(map.paint("floor", position, 0), "Could not erase a floor tile");
    require(map.paint("floor", position, floor[position]), "Could not restore a floor tile");
    const auto& props = map.layer("props_depth").at("objects");
    int furniture = -1;
    for (int i = 0; i < int(props.size()); ++i)
        if (property(props[i], "furniture_id").is_string() && !map.companions(i).empty()) {
            furniture = i;
            break;
        }
    require(furniture >= 0, "No floor furniture with a footprint");
    const auto ids = map.companions(furniture);
    const auto before = objectRect(props[furniture]);
    const auto collisionBefore = objectRect(map.layer("collision").at("objects").at(ids[0]));
    require(map.moveFurniture(furniture, ids, map.repairControl(furniture), map.tile, 0), "Could not move furniture");
    map.save(output);
    Map loaded(renderer, output);
    require(objectRect(loaded.layer("props_depth").at("objects").at(furniture)).x == before.x + map.tile,
            "Furniture position was lost after reload");
    const auto afterIds = loaded.companions(furniture);
    require(afterIds.size() == 1 &&
            objectRect(loaded.layer("collision").at("objects").at(afterIds[0])).x == collisionBefore.x + map.tile,
            "Furniture collision did not move with its sprite");
    require(loaded.wall(position + map.width * 2, {}, true), "Cannot erase a wall by its face");
    loaded.finishWalls();
    for (int row = 0; row < 3; ++row) {
        const int i = position + row * map.width;
        require(loaded.layer("walls").at("data").at(i) == 0 && !wallBlocks(loaded, i),
                "Erased wall kept art or collision");
    }
    loaded.save(output);
    Map erased(renderer, output);
    require(erased.contour(position).top == 0 && erased.contour(position + 1).top != 0,
            "Erase changed a neighboring segment or did not persist");

    int existing = 0;
    while (existing < int(original.contours.size())) {
        const auto& wall = original.contours[existing];
        if (wall.top && wall.upper && wall.lower) break;
        ++existing;
    }
    require(existing < int(original.contours.size()), "No existing horizontal contour");
    map.restore(original);
    require(map.wall(existing, {}, true), "Cannot erase an existing wall contour");
    map.finishWalls();
    require(map.layer("walls").at("data").at(existing) == 0, "Original cap remains after erasing");
}

void draftRoundTrip(SDL_Renderer* renderer, const fs::path& input, const fs::path& output) {
    const auto scratch = output.parent_path() / ("tile-editor-drafts-" + std::to_string(SDL_GetPerformanceCounter()));
    struct Cleanup {
        fs::path path;
        ~Cleanup() { std::error_code error; fs::remove_all(path, error); }
    } cleanup{scratch};
    fs::create_directories(scratch / "recovery");
    const auto source = scratch / pathFromUtf8("Рабочая карта.tmj");
    const auto draft = scratch / "recovery" / pathFromUtf8("Черновик.tmj");
    const auto copy = scratch / pathFromUtf8("Новая карта");

    Map edited(renderer, input);
    edited.save(source);
    const auto floor = edited.layer("floor").at("data").get<std::vector<int>>();
    const auto filled = std::ranges::find_if(floor, [](int gid) { return gid != 0; });
    require(filled != floor.end(), "No tile for draft test");
    const int cell = int(filled - floor.begin());
    const auto before = edited.snapshot();
    require(edited.paint("floor", cell, 0), "Could not edit before autosave");
    const auto after = edited.snapshot();
    edited.saveDraft(draft);
    require(edited.file == fs::absolute(source), "Autosave changed the active file");
    require(Map(renderer, source).layer("floor").at("data").at(cell) == *filled,
            "Autosave changed the source file");
    Map restored(renderer, draft, true);
    require(restored.file == fs::absolute(source), "Recovered draft lost its source filename");
    require(restored.layer("floor").at("data").at(cell) == 0, "Draft did not restore the edit");

    edited.restore(before);
    edited.saveDraft(draft);
    require(Map(renderer, draft, true).layer("floor").at("data").at(cell) == *filled,
            "Draft did not record the undone revision");
    edited.restore(after);
    edited.saveDraft(draft);
    require(Map(renderer, draft, true).layer("floor").at("data").at(cell) == 0,
            "Draft did not record the redone revision");

    restored.save(restored.file);
    Map committed(renderer, source);
    require(committed.layer("floor").at("data").at(cell) == 0, "Recovery did not save to the original");
    require(property(committed.data, "vz_editor_draft_source").is_null(), "Draft metadata leaked into the map");
    require(committed.paint("floor", cell, *filled), "Could not edit for Save As test");
    committed.saveDraft(draft);
    fs::last_write_time(source, fs::last_write_time(source) + std::chrono::seconds(2));
    Map conflicted(renderer, draft, true);
    bool conflict = false;
    try { conflicted.save(source); }
    catch (const std::runtime_error&) { conflict = true; }
    require(conflict, "Restored draft overwrote a newer source file");
    conflicted.save(copy);
    require(conflicted.file == fs::absolute(copy).concat(".tmj"), "Save As did not add the extension");
    require(Map(renderer, conflicted.file).layer("floor").at("data").at(cell) == *filled,
            "Save As did not save the edited copy");
    require(Map(renderer, source).layer("floor").at("data").at(cell) == 0,
            "Save As changed the original file");
}

void placeCharacters(SDL_Renderer* renderer, const fs::path& input, const fs::path& output) {
    Map map(renderer, input);
    require(map.placementObject(-1) && map.placementObject(-1)->at("name") == "start",
            "The courtyard must use the named start spawn");
    const auto npcs = map.npcIndices();
    for (const char* name : {"npc_redhead", "hoshi_kitchen", "npc_alpina"}) {
        require(std::any_of(npcs.begin(), npcs.end(), [&](int id) {
            return map.placementObject(id)->value("name", "") == name;
        }), "A courtyard NPC is missing from the placement tool");
    }
    const int npc = npcs.front();
    const auto initial = map.snapshot();
    const auto previousStart = map.placementPoint(-1);
    const auto previousNpc = map.placementPoint(npc);
    require(!map.canPlace(-1, {-1, -1}), "Starting outside the map should fail");
    require(!map.canPlace(-1, map.placementPoint(npc)), "Starting on an NPC should fail");
    const auto placeFirstFree = [&](int id) {
        const auto previous = map.placementPoint(id);
        for (int row = 1; row < map.height; ++row)
            for (int col = 1; col < map.width; ++col) {
                const SDL_FPoint point{(col + .5f) * map.tile, (row + .75f) * map.tile};
                if (std::abs(point.x - previous.x) + std::abs(point.y - previous.y) > map.tile
                    && map.place(id, point)) return point;
            }
        throw std::runtime_error("No free placement cell in test map");
    };
    const auto player = placeFirstFree(-1);
    const auto npcPosition = placeFirstFree(npc);
    map.save(output);
    Map reopened(renderer, output);
    require(reopened.placementPoint(-1).x == player.x && reopened.placementPoint(-1).y == player.y,
            "Player start did not persist");
    require(reopened.placementPoint(npc).x == npcPosition.x && reopened.placementPoint(npc).y == npcPosition.y,
            "NPC feet did not persist");
    require(!reopened.canPlace(npc, player), "An NPC cannot cover the player start");
    map.restore(initial);
    require(map.placementPoint(-1).x == previousStart.x && map.placementPoint(-1).y == previousStart.y &&
            map.placementPoint(npc).x == previousNpc.x && map.placementPoint(npc).y == previousNpc.y,
            "Undo did not restore actor positions");
}

void rotatePlanters(SDL_Renderer* renderer, const fs::path& input, const fs::path& output) {
    Map map(renderer, input.parent_path().parent_path() / "Locations/Garden/planters.tmj");
    const auto initial = map.snapshot();
    const auto& props = map.layer("props_depth").at("objects");
    auto& collisions = map.layer("collision").at("objects");
    require(props.size() == 6, "Expected all three planters in both orientations");
    for (int i = 0; i < int(props.size()); ++i) {
        const auto id = map.companions(i).at(0);
        const auto before = objectRect(collisions.at(id));
        const auto sprite = property(props[i], "sprite");
        const auto alternate = property(props[(i + 3) % 6], "sprite");
        require(map.rotateFurniture(i) == Rotation::Applied && property(props[i], "sprite") == alternate,
                "Planter rotation did not select the other sprite");
        const auto after = objectRect(collisions.at(id));
        require(after.w == before.h && after.h == before.w && map.companions(i) == std::vector{id}
                && after.x + after.w / 2 == before.x + before.w / 2
                && after.y + after.h / 2 == before.y + before.h / 2,
                "Rotation changed the collision center or detached the collision");
        require(map.rotateFurniture(i) == Rotation::Applied && property(props[i], "sprite") == sprite,
                "Could not rotate the planter back");
    }

    require(map.rotateFurniture(0) == Rotation::Applied, "Could not rotate the planter before saving");
    const auto rotated = map.snapshot();
    map.restore(initial);
    require(property(map.layer("props_depth").at("objects").at(0), "footprint_width") == 3,
            "Undo did not restore the horizontal footprint");
    map.restore(rotated);
    map.save(output);
    Map loaded(renderer, output);
    require(property(loaded.layer("props_depth").at("objects").at(0), "footprint_width") == 1
            && loaded.rotateFurniture(0) == Rotation::Applied,
            "Saved rotation could not be loaded and rotated back");

    auto& loadedCollisions = loaded.layer("collision").at("objects");
    const auto before = objectRect(loadedCollisions.at(loaded.companions(0).at(0)));
    loadedCollisions.push_back({{"type", "wall"}, {"name", "Wall"}, {"x", before.x + 16},
                                {"y", before.y - 16}, {"width", 16}, {"height", 16}});
    const auto blocked = loaded.data;
    require(loaded.rotateFurniture(0) == Rotation::Blocked && loaded.data == blocked,
            "Blocked rotation modified the map");
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 3 || !SDL_Init(SDL_INIT_VIDEO)) return 1;
    int result = 0;
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
        SDL_CreateSurface(64, 64, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        surface ? SDL_CreateSoftwareRenderer(surface.get()) : nullptr, SDL_DestroyRenderer);
    try {
        require(bool(renderer), SDL_GetError());
        roundTrip(renderer.get(), pathFromUtf8(argv[1]), pathFromUtf8(argv[2]));
        draftRoundTrip(renderer.get(), pathFromUtf8(argv[1]), pathFromUtf8(argv[2]));
        placeCharacters(renderer.get(), pathFromUtf8(argv[1]), pathFromUtf8(argv[2]));
        rotatePlanters(renderer.get(), pathFromUtf8(argv[1]), pathFromUtf8(argv[2]));
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        result = 1;
    }
    renderer.reset();
    surface.reset();
    SDL_Quit();
    return result;
}
