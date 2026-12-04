#pragma once

#include <SDL3/SDL.h>
#include "json.hpp"

#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace editor {
namespace fs = std::filesystem;
using Json = nlohmann::json;

std::string utf8(const fs::path& path);
fs::path pathFromUtf8(std::string_view path);
const Json& property(const Json& object, std::string_view name);

struct TextureDelete {
    void operator()(SDL_Texture* texture) const { SDL_DestroyTexture(texture); }
};
using Texture = std::unique_ptr<SDL_Texture, TextureDelete>;

struct Tileset {
    std::string name;
    fs::path definition, image;
    int first, count, columns, tile, margin, spacing;
    Texture texture;
    SDL_FRect source(int gid) const;
};

Texture loadTexture(SDL_Renderer* renderer, const fs::path& path);
SDL_FRect objectRect(const Json& object);

struct Wall {
    int top = 0, upper = 0, lower = 0;
    bool operator==(const Wall&) const = default;
};

enum class Rotation { Unsupported, Blocked, Applied };

class Map {
public:
    struct State {
        Json data;
        std::vector<Wall> contours;
        std::vector<int> baseWall, visibleOwners;
        bool wallChanged;
    };

    fs::path file, exploration;
    Json data;
    int width = 0, height = 0, tile = 0;
    std::vector<Tileset> tilesets;
    std::vector<std::string> paintLayers;
    std::vector<Wall> materials;

    Map(SDL_Renderer* renderer, const fs::path& input, bool recover = false);
    Json& layer(std::string_view name);
    const Json& layer(std::string_view name) const;
    const Tileset* tileset(int gid) const;
    int index(int x, int y) const;
    bool paint(std::string_view name, int index, int gid);
    bool wall(int index, Wall material, bool erase);
    int contourAt(int index) const;
    Wall contour(int index) const;
    void finishWalls();
    State snapshot() const;
    void restore(State state);

    int pickFurniture(float x, float y) const;
    int pickDetail(std::string_view kind, float x, float y, float tolerance = 0.f) const;
    bool managedDetails() const;
    bool moveLight(int index, int dx, int dy);
    bool adjustLight(int index, int field, int direction);
    std::vector<int> companions(int furniture) const;
    int repairControl(int furniture) const;
    bool moveFurniture(int furniture, const std::vector<int>& collisions,
                       int repair, int dx, int dy);
    Rotation rotateFurniture(int furniture);
    std::vector<int> npcIndices() const;
    const Json* placementObject(int npc) const;
    SDL_FPoint placementPoint(int npc) const;
    bool canPlace(int npc, SDL_FPoint point) const;
    bool place(int npc, SDL_FPoint point);
    void save(fs::path destination);
    void saveDraft(const fs::path& destination) const;

private:
    std::array<int, 16> tops_{};
    std::vector<Wall> contours_;
    std::vector<int> baseWall_, visibleOwners_;
    std::vector<bool> baseBlocked_, stairs_;
    bool wallChanged_ = false;
    std::string diskVersion_, detailsVersion_;

    Json rebased(const fs::path& destination) const;
    void saveDetails(const fs::path& destination, const Json& output);
    bool fitsDetail(const Json& object, std::string_view kind, int dx, int dy) const;
    void readWalls();
    void renderWalls(int changed);
    bool wallCollision(const Json& object) const;
};

} // namespace editor
