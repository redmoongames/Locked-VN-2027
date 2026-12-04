#include "map.h"

#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <algorithm>
#include <bit>
#include <climits>
#include <chrono>
#include <charconv>
#include <cmath>
#include <fstream>
#include <map>
#include <ranges>
#include <set>
#include <stdexcept>
#include <tuple>

namespace editor {
namespace {

constexpr std::string_view draftSource = "vz_editor_draft_source";
constexpr std::string_view draftVersion = "vz_editor_draft_version";
constexpr std::string_view detailsFormat = "locked-location-details";

fs::path detailsPath(fs::path file) { return file.replace_extension(".details.json"); }

Json readJson(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Не удалось открыть " + utf8(path));
    return Json::parse(input);
}

std::string diskStamp(const fs::path& path) {
    std::error_code error;
    const auto timestamp = fs::last_write_time(path, error);
    const auto nanos = std::chrono::duration_cast<std::chrono::nanoseconds>(timestamp.time_since_epoch());
    return error ? std::string{} : std::to_string(nanos.count());
}

void writeJson(const fs::path& path, const Json& value) {
    auto temp = path;
    temp += ".tmp-" + std::to_string(SDL_GetPerformanceCounter());
    try {
        std::ofstream out(temp, std::ios::binary);
        const std::string encoded = value.dump(2) + "\n";
        out.write(encoded.data(), std::streamsize(encoded.size()));
        out.close();
        if (!out) throw std::runtime_error("Не удалось записать файл карты.");
        if (!SDL_RenamePath(utf8(temp).c_str(), utf8(path).c_str()))
            throw std::runtime_error("Не удалось заменить карту: " + std::string(SDL_GetError()));
    } catch (...) {
        std::error_code error;
        fs::remove(temp, error);
        throw;
    }
}

void setProperty(Json& object, std::string_view name, std::string_view type, Json value) {
    if (!object.contains("properties")) object["properties"] = Json::array();
    auto& props = object["properties"];
    auto it = std::ranges::find_if(props, [&](const Json& p) { return p.at("name") == name; });
    if (it == props.end()) props.push_back({{"name", name}, {"type", type}, {"value", std::move(value)}});
    else (*it)["value"] = std::move(value);
}

struct Image {
    int width = 0, height = 0;
    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels{nullptr, stbi_image_free};

    explicit Image(const fs::path& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file) return;
        const std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)), {});
        if (!bytes.empty() && bytes.size() <= INT_MAX)
            pixels.reset(stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()),
                                               &width, &height, nullptr, 4));
    }

    unsigned rgb(int x, int y) const {
        if (!pixels || x < 0 || y < 0 || x >= width || y >= height) return 0;
        const auto* p = pixels.get() + (y * width + x) * 4;
        return (unsigned(p[0]) << 16) | (unsigned(p[1]) << 8) | p[2];
    }
};

fs::path relativeTo(const fs::path& target, const fs::path& parent) {
    auto relative = target.lexically_relative(parent);
    return relative.empty() ? target : relative;
}

bool inside(SDL_FRect r, float x, float y) {
    return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

float depth(const Json& o) {
    if (property(o, "mount") == "ceiling") return INFINITY;
    const auto r = objectRect(o);
    const auto& offset = property(o, "depth_offset");
    return r.y + (o.value("gid", 0) ? 0.f : r.h) + (offset.is_number() ? offset.get<float>() : 0.f);
}

bool movable(const Json& o) {
    const auto type = o.value("type", "");
    return (type == "sprite" || type == "atlas_sprite" || o.value("gid", 0) != 0)
           && property(o, "depth_offset") != -100 && o.value("visible", true);
}

float number(const Json& o, std::string_view name, float fallback) {
    const auto& value = property(o, name);
    return value.is_number() ? value.get<float>() : fallback;
}

bool overlaps(SDL_FRect a, SDL_FRect b) {
    return a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y;
}

SDL_FPoint actorFeet(const Json& o) {
    const auto rect = objectRect(o);
    return {rect.x + rect.w / 2, rect.y + rect.h + number(o, "foot_offset", 0)};
}

SDL_FRect feetRect(SDL_FPoint feet, const Json& o, bool player) {
    const float w = number(o, player ? "player_foot_width" : "foot_width", 14);
    const float h = number(o, player ? "player_foot_height" : "foot_height", 8);
    return {feet.x - w / 2, feet.y - h, w, h};
}

} // namespace

std::string utf8(const fs::path& path) {
    const auto string = path.generic_u8string();
    return {string.begin(), string.end()};
}

fs::path pathFromUtf8(std::string_view path) {
    return fs::path(std::u8string(path.begin(), path.end()));
}

const Json& property(const Json& object, std::string_view name) {
    const static Json absent;
    if (auto props = object.find("properties"); props != object.end())
        for (const auto& entry : *props)
            if (entry.at("name") == name) return entry.at("value");
    return absent;
}

SDL_FRect objectRect(const Json& object) {
    SDL_FRect rect{object.value("x", 0.f), object.value("y", 0.f),
                   object.value("width", 0.f), object.value("height", 0.f)};
    if (object.value("gid", 0) != 0) rect.y -= rect.h;
    return rect;
}

SDL_FRect Tileset::source(int gid) const {
    const int id = gid - first;
    return {float(margin + (id % columns) * (tile + spacing)),
            float(margin + (id / columns) * (tile + spacing)), float(tile), float(tile)};
}

Texture loadTexture(SDL_Renderer* renderer, const fs::path& path) {
    const Image image(path);
    if (!image.pixels) return {};
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
        SDL_CreateSurfaceFrom(image.width, image.height, SDL_PIXELFORMAT_RGBA32,
                              image.pixels.get(), image.width * 4), SDL_DestroySurface);
    Texture texture(surface ? SDL_CreateTextureFromSurface(renderer, surface.get()) : nullptr);
    if (texture) SDL_SetTextureScaleMode(texture.get(), SDL_SCALEMODE_NEAREST);
    return texture;
}

Map::Map(SDL_Renderer* renderer, const fs::path& input, bool recover)
    : file(fs::absolute(input).lexically_normal()), data(readJson(file)) {
    diskVersion_ = diskStamp(file);
    width = data.at("width");
    height = data.at("height");
    tile = data.at("tilewidth");
    if (width <= 0 || height <= 0 || width > 1024 || height > 1024
        || (tile != 16 && tile != 24 && tile != 32) || data.at("tileheight") != tile
        || data.value("orientation", "") != "orthogonal" || data.value("infinite", false))
        throw std::runtime_error("Нужна конечная ортогональная карта игры.");

    const auto& root = property(data, "vz_editor_exploration");
    exploration = root.is_string() ? file.parent_path() / pathFromUtf8(root.get<std::string>())
                                   : file.parent_path().parent_path();
    exploration = exploration.lexically_normal();
    for (const auto& ref : data.at("tilesets")) {
        const auto path = (file.parent_path() / pathFromUtf8(ref.at("source").get<std::string>())).lexically_normal();
        const auto ts = readJson(path);
        Tileset set{ts.value("name", utf8(path.stem())), path,
                    (path.parent_path() / pathFromUtf8(ts.at("image").get<std::string>())).lexically_normal(),
                    ref.at("firstgid"), ts.at("tilecount"), ts.at("columns"),
                    ts.at("tilewidth"), ts.value("margin", 0), ts.value("spacing", 0), {}};
        if (set.tile != tile || ts.at("tileheight") != tile || set.columns <= 0 || set.count <= 0
            || set.first <= 0 || set.count > 100000 || set.first > 0x0fff0000)
            throw std::runtime_error("Неподдерживаемый набор тайлов.");
        set.texture = loadTexture(renderer, set.image);
        if (!set.texture) throw std::runtime_error("Не найден атлас " + utf8(set.image));
        tilesets.push_back(std::move(set));
    }
    for (const auto& l : data.at("layers")) {
        if (l.at("type") == "tilelayer") {
            if (!l.at("data").is_array() || l.at("data").size() != size_t(width * height))
                throw std::runtime_error("Неподдерживаемый слой тайлов.");
            if (l.at("name") != "walls") paintLayers.push_back(l.at("name"));
        }
    }
    readWalls();
    if (recover) {
        const auto& original = property(data, draftSource);
        const auto& version = property(data, draftVersion);
        if (!original.is_string() || !version.is_string())
            throw std::runtime_error("Этот файл не является черновиком редактора.");
        auto source = pathFromUtf8(original.get<std::string>());
        if (!source.is_absolute() || source.extension() != ".tmj" || source == file)
            throw std::runtime_error("В черновике не указан путь к исходной карте.");
        file = source.lexically_normal();
        diskVersion_ = version.get<std::string>();
    }
    if (auto props = data.find("properties"); props != data.end())
        std::erase_if(props->get_ref<Json::array_t&>(), [](const auto& entry) {
            return entry.at("name") == draftSource || entry.at("name") == draftVersion;
        });
    detailsVersion_ = diskStamp(detailsPath(file));
}

bool Map::managedDetails() const {
    return property(data, "vz_editor_map") == utf8(file.stem());
}

const Json& Map::layer(std::string_view name) const {
    for (const auto& candidate : data.at("layers"))
        if (candidate.at("name") == name) return candidate;
    throw std::runtime_error("На карте отсутствует слой " + std::string(name));
}

Json& Map::layer(std::string_view name) {
    return const_cast<Json&>(std::as_const(*this).layer(name));
}

const Tileset* Map::tileset(int gid) const {
    for (const auto& set : tilesets)
        if (gid >= set.first && gid - set.first < set.count) return &set;
    return nullptr;
}

int Map::index(int x, int y) const {
    return x >= 0 && y >= 0 && x < width && y < height ? y * width + x : -1;
}

bool Map::paint(std::string_view name, int i, int gid) {
    if (i < 0 || i >= width * height || (gid && !tileset(gid))) return false;
    auto& cell = layer(name).at("data").at(i);
    if (cell == gid) return false;
    cell = gid;
    return true;
}

bool Map::wallCollision(const Json& o) const {
    return o.value("type", "") == "wall" || o.value("name", "") == "Стена или пустота";
}

void Map::readWalls() {
    const auto& walls = layer("walls").at("data");
    const auto& floor = layer("floor").at("data");
    const auto size = walls.size();
    contours_.resize(size);
    baseWall_ = walls.get<std::vector<int>>();
    visibleOwners_.assign(size, -1);
    baseBlocked_.assign(size, false);
    stairs_.assign(size, false);

    const auto mark = [&](const Json& obj, std::vector<bool>& grid) {
        const auto rect = objectRect(obj);
        const int row = std::max(0, int(std::floor(rect.y / tile)));
        const int col = std::max(0, int(std::floor(rect.x / tile)));
        const int bottom = std::min(height, int(std::ceil((rect.y + rect.h) / tile)));
        const int right = std::min(width, int(std::ceil((rect.x + rect.w) / tile)));
        for (int y = row; y < bottom; ++y)
            for (int x = col; x < right; ++x) grid[index(x, y)] = true;
    };
    for (const auto& o : layer("collision").at("objects"))
        if (wallCollision(o)) mark(o, baseBlocked_);
    for (const auto& o : layer("triggers").at("objects"))
        if (o.value("type", "") == "stairs") mark(o, stairs_);

    // Identify cap art in the courtyard atlas. Other atlases can use a material
    // assembled from any three individual palette tiles.
    std::map<int, bool> caps;
    std::set<int> lowerCourses;
    for (const auto& set : tilesets) {
        if (set.name != "Courtyard terrain" || set.tile != 16) continue;
        const Image atlas(set.image);
        for (int gid = set.first; gid < set.first + set.count; ++gid) {
            const auto rect = set.source(gid);
            const auto rgb = [&](int x, int y) { return atlas.rgb(int(rect.x) + x, int(rect.y) + y); };
            if (rgb(8, 8) == 0x050609) {
                unsigned rim = 0;
                for (const auto& [bit, x, y] : {std::tuple{1, 8, 0}, {2, 8, 15}, {4, 0, 8}, {8, 15, 8}})
                    if (rgb(x, y) == 0x65717a) rim |= bit;
                tops_[rim] = gid;
                caps[gid] = true;
            } else if (rgb(8, 0) == 0x253842 || rgb(8, 0) == 0xa0b0ad || rgb(8, 0) == 0x637f8b) {
                caps[gid] = false;
            } else if (rgb(8, 14) == 0x28303a || rgb(8, 12) == 0x849d9b) {
                lowerCourses.insert(gid);
            }
        }
    }

    const auto& metadata = property(data, "vz_editor_contours");
    if (metadata.is_string()) {
        for (const auto& item : Json::parse(metadata.get<std::string>())) {
            const int i = item.at(0);
            if (i < 0 || i >= int(size)) throw std::runtime_error("Координата стены вне карты.");
            const Wall value{item.at(1), item.at(2), item.at(3)};
            if (!tileset(value.top) || (value.upper && !tileset(value.upper))
                || (value.lower && !tileset(value.lower)))
                throw std::runtime_error("Неизвестный тайл в контуре стены.");
            contours_[i] = value;
        }
    } else {
        for (size_t i = 0; i < size; ++i)
            if (caps.contains(baseWall_[i])) contours_[i].top = baseWall_[i];
        for (int i = int(size) - 1; i >= 0; --i) {
            if (!contours_[i].top) continue;
            const int upper = i + width, lower = upper + width;
            // A vertical cap can obscure the first course in a junction.
            if (upper < int(size) && !contours_[upper].top && !lowerCourses.contains(baseWall_[upper])) {
                contours_[i].upper = baseWall_[upper];
                baseWall_[upper] = 0;
            }
            if (lower < int(size) && !contours_[lower].top && lowerCourses.contains(baseWall_[lower])
                && (contours_[i].upper || contours_[upper].top)) {
                contours_[i].lower = baseWall_[lower];
                baseWall_[lower] = 0;
            }
        }
    }
    std::map<std::pair<int, int>, int> frequency;
    for (int i = 0; i < int(size); ++i) {
        const auto [top, face, foot] = contours_[i];
        if (top) {
            visibleOwners_[i] = i;
            baseWall_[i] = 0;
        }
        if (face && i + width < int(size) && !contours_[i + width].top) {
            visibleOwners_[i + width] = i;
            baseWall_[i + width] = 0;
        }
        if (foot && i + 2 * width < int(size) && !contours_[i + 2 * width].top) {
            if (visibleOwners_[i + 2 * width] < i)
                visibleOwners_[i + 2 * width] = i;
            baseWall_[i + 2 * width] = 0;
        }
        if (top && caps.contains(top) && caps.at(top) && face && foot) ++frequency[{face, foot}];
        if (walls[i] != 0 && floor[i] != 0) baseBlocked_[i] = false;
    }
    std::vector<std::pair<int, Wall>> ranked;
    const auto top = std::ranges::find_if(tops_, [](int gid) { return gid != 0; });
    for (const auto& [face, count] : frequency)
        ranked.emplace_back(count, Wall{*top, face.first, face.second});
    std::stable_sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    for (const auto& [_, material] : ranked) materials.push_back(material);
}

Wall Map::contour(int i) const {
    return i >= 0 && i < int(contours_.size()) ? contours_[i] : Wall{};
}

int Map::contourAt(int i) const {
    return i < 0 || i >= int(contours_.size()) ? -1 : visibleOwners_[i];
}

bool Map::wall(int i, Wall material, bool erase) {
    if (i < 0 || i >= int(contours_.size())) return false;
    if (erase) {
        if (const int owner = contourAt(i); owner >= 0) {
            contours_[owner] = {};
            i = owner;
        } else if (baseWall_[i]) {
            baseWall_[i] = 0;
        } else return false;
    } else {
        if (!material.top || !material.upper || !material.lower || i / width + 2 >= height
            || contours_[i] == material) return false;
        contours_[i] = material;
    }
    wallChanged_ = true;
    renderWalls(i);
    return true;
}

void Map::renderWalls(int changed) {
    const int size = int(contours_.size());
    const int cx = changed % width, cy = changed / width;
    for (const auto& [dx, dy] : {std::pair{0, 0}, {0, -1}, {0, 1}, {-1, 0}, {1, 0}}) {
        const int x = cx + dx, y = cy + dy, i = index(x, y);
        if (i < 0 || !contours_[i].top || std::ranges::find(tops_, contours_[i].top) == tops_.end()) continue;
        unsigned mask = 0;
        for (const auto& [bit, sx, sy] : {std::tuple{1, 0, -1}, {2, 0, 1}, {4, -1, 0}, {8, 1, 0}})
            if (!contour(index(x + sx, y + sy)).top) mask |= bit;
        int nearest = 5;
        for (unsigned candidate = 0; candidate < tops_.size(); ++candidate) {
            const int distance = std::popcount(candidate ^ mask);
            if (tops_[candidate] && distance < nearest) {
                nearest = distance;
                contours_[i].top = tops_[candidate];
            }
        }
    }
    auto walls = baseWall_;
    std::ranges::fill(visibleOwners_, -1);
    for (int i = 0; i < size; ++i) {
        const auto [top, upper, lower] = contours_[i];
        if (!top) continue;
        for (const auto& [delta, gid] : {std::pair{width, upper}, {width * 2, lower}}) {
            if (gid && i + delta < size) {
                walls[i + delta] = gid;
                visibleOwners_[i + delta] = i;
            }
        }
    }
    for (int i = 0; i < size; ++i) {
        const int top = contours_[i].top;
        if (!top) continue;
        walls[i] = top;
        visibleOwners_[i] = i;
    }
    layer("walls")["data"] = walls;
}

Map::State Map::snapshot() const {
    return {data, contours_, baseWall_, visibleOwners_, wallChanged_};
}

void Map::restore(State state) {
    data = std::move(state.data);
    contours_ = std::move(state.contours);
    baseWall_ = std::move(state.baseWall);
    visibleOwners_ = std::move(state.visibleOwners);
    wallChanged_ = state.wallChanged;
}

void Map::finishWalls() {
    if (!wallChanged_) return;
    auto& collisions = layer("collision").at("objects");
    std::erase_if(collisions.get_ref<Json::array_t&>(), [&](const auto& o) { return wallCollision(o); });
    const auto& walls = layer("walls").at("data");
    int next = data.value("nextobjectid", 1);
    for (const auto& l : data.at("layers"))
        if (l.contains("objects"))
            for (const auto& o : l["objects"]) next = std::max(next, o.at("id").get<int>() + 1);
    const auto blocked = [&](int i) {
        return !stairs_[i] && (baseBlocked_[i] || walls[i] != 0);
    };
    // Merge matching horizontal runs into rectangles on successive rows.
    std::map<std::pair<int, int>, int> previous;
    for (int y = 0; y < height; ++y) {
        std::map<std::pair<int, int>, int> current;
        for (int x = 0; x < width;) {
            if (!blocked(index(x, y))) { ++x; continue; }
            const int left = x;
            while (x < width && blocked(index(x, y))) ++x;
            const auto run = std::pair{left, x - left};
            if (auto row = previous.find(run); row != previous.end()) {
                collisions[row->second]["height"] = collisions[row->second]["height"].get<int>() + tile;
                current.emplace(run, row->second);
            } else {
                current.emplace(run, int(collisions.size()));
                collisions.push_back({{"id", next++}, {"type", "wall"}, {"name", "Стена или граница карты"},
                                      {"x", left * tile}, {"y", y * tile}, {"width", run.second * tile},
                                      {"height", tile}, {"visible", true}});
            }
        }
        previous = std::move(current);
    }
    data["nextobjectid"] = next;
    Json entries = Json::array();
    for (int i = 0; i < int(contours_.size()); ++i) {
        const auto [top, upper, lower] = contours_[i];
        if (top) entries.push_back({i, top, upper, lower});
    }
    setProperty(data, "vz_editor_contours", "string", entries.dump());
    wallChanged_ = false;
}

int Map::pickFurniture(float x, float y) const {
    const auto& objects = layer("props_depth").at("objects");
    int best = -1;
    float closest = -INFINITY;
    for (int i = 0; i < int(objects.size()); ++i) {
        const auto& o = objects[i];
        if (movable(o) && inside(objectRect(o), x, y) && depth(o) >= closest) {
            best = i;
            closest = depth(o);
        }
    }
    return best;
}

int Map::pickDetail(std::string_view kind, float x, float y, float tolerance) const {
    const auto& objects = layer(kind == "light" ? "lights" : "props_depth").at("objects");
    int best = -1;
    float closest = kind == "light" ? -tolerance : -INFINITY;
    for (int i = 0; i < int(objects.size()); ++i) {
        const auto& object = objects[i];
        if (!object.value("visible", true) || property(object, "vz_detail_kind") != kind) continue;
        const auto rect = objectRect(object);
        const float distance = kind == "light" ? -std::hypot(rect.x - x, rect.y - y) : depth(object);
        if ((kind == "light" || inside(rect, x, y)) && distance >= closest) {
            best = i;
            closest = distance;
        }
    }
    return best;
}

bool Map::fitsDetail(const Json& object, std::string_view kind, int dx, int dy) const {
    auto rect = objectRect(object);
    if (kind == "light") {
        rect.x += dx;
        rect.y += dy;
        return inside({0, 0, float(width * tile), float(height * tile)}, rect.x, rect.y);
    }
    const bool mounted = kind == "wall";
    if (mounted) {
        rect = {number(object, "wall_x", rect.x), number(object, "wall_y", rect.y),
                number(object, "wall_width", rect.w), number(object, "wall_height", rect.h)};
    } else {
        rect = {number(object, "footprint_x", rect.x + rect.w / 2),
                number(object, "footprint_y", rect.y + std::max(0.f, rect.h - 1)),
                number(object, "footprint_width", 1.f / tile) * tile,
                number(object, "footprint_depth", 1.f / tile) * tile};
    }
    rect.x += dx;
    rect.y += dy;
    if (rect.x < 0 || rect.y < 0 || rect.x + rect.w > width * tile || rect.y + rect.h > height * tile)
        return false;
    const auto& walls = layer("walls").at("data");
    const auto& floor = layer("floor").at("data");
    const auto* mountCells = property(data, "vz_wall_mount_cells").get_ptr<const std::string*>();
    const bool useMountCells = managedDetails() && mountCells && mountCells->size() == size_t(width * height);
    const int right = int(std::ceil((rect.x + rect.w) / tile));
    const int bottom = int(std::ceil((rect.y + rect.h) / tile));
    for (int y = int(rect.y / tile); y < bottom; ++y)
        for (int x = int(rect.x / tile); x < right; ++x) {
            const int i = index(x, y);
            if (mounted && (useMountCells ? (*mountCells)[i] == '1' : walls[i] != 0)) return true;
            if (!mounted && (walls[i] != 0 || floor[i] == 0)) return false;
        }
    return !mounted;
}

bool Map::moveLight(int i, int dx, int dy) {
    auto& object = layer("lights").at("objects").at(i);
    if (property(object, "vz_detail_kind") != "light" || (!dx && !dy) || !fitsDetail(object, "light", dx, dy))
        return false;
    object["x"] = object.at("x").get<double>() + dx;
    object["y"] = object.at("y").get<double>() + dy;
    return true;
}

bool Map::adjustLight(int i, int field, int direction) {
    auto& object = layer("lights").at("objects").at(i);
    if (property(object, "vz_detail_kind") != "light") return false;
    if (field == 0 || field == 1) {
        const char* key = field == 0 ? "radius" : "intensity";
        const float current = number(object, key, field == 0 ? 48.f : 1.f);
        const float value = field == 0 ? std::clamp(current + direction * 4.f, 4.f, 1024.f)
            : std::clamp(std::round(current * 20.f + direction) / 20.f, .05f, 10.f);
        if (value == current) return false;
        setProperty(object, key, "float", value);
        return true;
    }
    if (field < 2 || field > 4) return false;
    const auto& savedColor = property(object, "color");
    if (!savedColor.is_string()) return false;
    std::string color = savedColor.get<std::string>();
    if (color.size() != 7 || color.front() != '#') return false;
    const size_t start = 1 + (field - 2) * 2;
    unsigned value = 0;
    const auto* begin = color.data() + start;
    const auto parsed = std::from_chars(begin, begin + 2, value, 16);
    if (parsed.ec != std::errc{} || parsed.ptr != begin + 2) return false;
    const int next = std::clamp(int(value) + direction * 8, 0, 255);
    if (next == int(value)) return false;
    constexpr char digits[] = "0123456789abcdef";
    color[start] = digits[next / 16];
    color[start + 1] = digits[next % 16];
    setProperty(object, "color", "string", color);
    return true;
}

std::vector<int> Map::companions(int furniture) const {
    const auto& objects = layer("props_depth").at("objects");
    const auto& prop = objects.at(furniture);
    if (property(prop, "wall_object_id").is_string() || property(prop, "mount") == "ceiling") return {};
    const auto& collisions = layer("collision").at("objects");
    const auto& detail = property(prop, "vz_detail_id");
    if (detail.is_string()) {
        std::vector<int> linked;
        for (int i = 0; i < int(collisions.size()); ++i)
            if (property(collisions[i], "vz_detail_id") == detail) linked.push_back(i);
        return linked;
    }
    const auto rect = objectRect(prop);
    const auto& fx = property(prop, "footprint_x");
    const auto& fy = property(prop, "footprint_y");
    int best = -1;
    float closest = float(tile) * 0.8f;
    for (int i = 0; i < int(collisions.size()); ++i) {
        const auto& o = collisions[i];
        if (wallCollision(o)) continue;
        const auto r = objectRect(o);
        if (fx.is_number() && fy.is_number() && r.x == fx.get<float>() && r.y == fy.get<float>()
            && r.w == property(prop, "footprint_width").get<float>() * tile
            && r.h == property(prop, "footprint_depth").get<float>() * tile) return {i};
        if (prop.at("name") != o.at("name")) continue;
        const float distance = std::hypot(r.x + r.w / 2 - rect.x - rect.w / 2,
                                          r.y + r.h - rect.y - rect.h);
        if (distance < closest) {
            best = i;
            closest = distance;
        }
    }
    return best < 0 ? std::vector<int>{} : std::vector<int>{best};
}

int Map::repairControl(int furniture) const {
    const auto& prop = layer("props_depth").at("objects").at(furniture);
    const auto& repair = property(prop, "repair_prop");
    if (!repair.is_string()) return -1;
    const auto& entities = layer("entities").at("objects");
    const auto rect = objectRect(prop);
    int best = -1;
    float closest = tile * 2.f;
    for (int i = 0; i < int(entities.size()); ++i) {
        const auto& o = entities[i];
        if (o.value("type", "") != "repair" || property(o, "repair_prop") != repair) continue;
        const auto r = objectRect(o);
        const float distance = std::hypot(r.x + r.w / 2 - rect.x - rect.w / 2,
                                          r.y + r.h / 2 - rect.y - rect.h);
        if (distance < closest) {
            best = i;
            closest = distance;
        }
    }
    return best;
}

bool Map::moveFurniture(int furniture, const std::vector<int>& collisions, int repair, int dx, int dy) {
    if (dx == 0 && dy == 0) return false;
    auto& prop = layer("props_depth").at("objects").at(furniture);
    auto& collision = layer("collision").at("objects");
    const auto rect = objectRect(prop);
    const auto& kind = property(prop, "vz_detail_kind");
    if (kind.is_string() && !fitsDetail(prop, kind.get<std::string>(), dx, dy)) return false;
    if (rect.x + dx + rect.w / 2 < 0 || rect.x + dx + rect.w / 2 >= width * tile
        || rect.y + dy + rect.h <= 0 || rect.y + dy + rect.h > height * tile) return false;
    if (property(prop, "wall_object_id").is_string()) {
        const auto& walls = layer("walls").at("data");
        const int left = std::max(0, int(std::floor((rect.x + dx) / tile)));
        const int top = std::max(0, int(std::floor((rect.y + dy) / tile)));
        const int right = std::min(width, int(std::ceil((rect.x + dx + rect.w) / tile)));
        const int bottom = std::min(height, int(std::ceil((rect.y + dy + rect.h) / tile)));
        bool mounted = false;
        for (int y = top; y < bottom && !mounted; ++y)
            for (int x = left; x < right && !mounted; ++x)
                mounted = walls[index(x, y)] != 0;
        if (!mounted) return false;
    }
    for (int id : collisions) {
        const auto r = objectRect(collision.at(id));
        if (r.x + dx < 0 || r.y + dy < 0 || r.x + r.w + dx > width * tile
            || r.y + r.h + dy > height * tile) return false;
    }
    const auto shift = [&](Json& o) {
        o["x"] = o.at("x").get<double>() + dx;
        o["y"] = o.at("y").get<double>() + dy;
    };
    shift(prop);
    if (prop.contains("properties")) {
        for (auto& entry : prop["properties"]) {
            if (entry.at("name") == "footprint_x" || entry.at("name") == "wall_x")
                entry["value"] = entry.at("value").get<int>() + dx;
            if (entry.at("name") == "footprint_y" || entry.at("name") == "wall_y")
                entry["value"] = entry.at("value").get<int>() + dy;
        }
    }
    for (int id : collisions) shift(collision.at(id));
    if (repair >= 0) shift(layer("entities").at("objects").at(repair));
    return true;
}

Rotation Map::rotateFurniture(int furniture) {
    auto& object = layer("props_depth").at("objects").at(furniture);
    const auto& sprite = property(object, "sprite");
    if (tile != 16 || object.value("type", "") != "sprite" || !sprite.is_string()
        || !sprite.get_ref<const std::string&>().starts_with("Locations/Garden/props/"))
        return Rotation::Unsupported;

    const auto path = exploration / "Locations/Garden/props.json";
    if (!fs::is_regular_file(path)) return Rotation::Unsupported;
    const auto catalog = readJson(path);
    const Json* target = nullptr;
    for (const auto& entry : catalog.at("props")) {
        if (!entry.contains("rotated")) continue;
        const auto& rotated = entry.at("rotated");
        if (entry.at("asset") == sprite) target = &rotated;
        if (rotated.at("asset") == sprite) target = &entry;
        if (target) break;
    }
    if (!target) return Rotation::Unsupported;

    const auto companions = this->companions(furniture);
    if (companions.size() != 1) return Rotation::Blocked;
    auto& collisions = layer("collision").at("objects");
    auto& footprint = collisions.at(companions.front());
    const auto before = objectRect(footprint);
    const auto [columns, rows] = target->at("feet").get<std::array<int, 2>>();
    const auto [spriteWidth, spriteHeight] = target->at("size").get<std::array<int, 2>>();
    const float w = float(columns * tile), h = float(rows * tile);
    const float centerX = before.x + before.w / 2, centerY = before.y + before.h / 2;
    const SDL_FRect after{centerX - w / 2, centerY - h / 2, w, h};
    if (after.x < 0 || after.y < 0 || after.x + w > width * tile || after.y + h > height * tile)
        return Rotation::Blocked;
    for (const auto& other : collisions)
        if (&other != &footprint && overlaps(after, objectRect(other))) return Rotation::Blocked;
    if (const auto* spawn = placementObject(-1); spawn && overlaps(after, feetRect(placementPoint(-1), data, true)))
        return Rotation::Blocked;

    object["x"] = centerX - spriteWidth / 2.f;
    object["y"] = after.y + h - spriteHeight;
    object["width"] = spriteWidth;
    object["height"] = spriteHeight;
    setProperty(object, "sprite", "string", target->at("asset"));
    setProperty(object, "footprint_x", "int", int(after.x));
    setProperty(object, "footprint_y", "int", int(after.y));
    setProperty(object, "footprint_width", "int", columns);
    setProperty(object, "footprint_depth", "int", rows);
    footprint["x"] = after.x;
    footprint["y"] = after.y;
    footprint["width"] = w;
    footprint["height"] = h;
    return Rotation::Applied;
}

std::vector<int> Map::npcIndices() const {
    std::vector<int> indices;
    const auto& entities = layer("entities").at("objects");
    for (int i = 0; i < int(entities.size()); ++i) {
        const auto& o = entities[i];
        if (o.value("type", "") == "character" && o.value("visible", true)
            && property(o, "patrol_min_x").is_null() && property(o, "combat_hp").is_null()
            && property(o, "enemy_kind").is_null() && property(o, "dungeon_slot").is_null())
            indices.push_back(i);
    }
    return indices;
}

const Json* Map::placementObject(int npc) const {
    if (npc >= 0) {
        const auto& entities = layer("entities").at("objects");
        return npc < int(entities.size()) ? &entities[npc] : nullptr;
    }
    const auto& spawns = layer("spawns").at("objects");
    for (const auto* name : {"mari_wing_entrance", "start"}) {
        const auto found = std::ranges::find_if(spawns, [&](const Json& point) { return point.at("name") == name; });
        if (found != spawns.end()) return &*found;
    }
    return nullptr;
}

SDL_FPoint Map::placementPoint(int npc) const {
    const auto& o = *placementObject(npc);
    return npc < 0 ? SDL_FPoint{o.at("x"), o.at("y")} : actorFeet(o);
}

bool Map::canPlace(int npc, SDL_FPoint point) const {
    const auto* object = placementObject(npc);
    if (!object || !std::isfinite(point.x) || !std::isfinite(point.y)) return false;
    const auto feet = feetRect(point, npc < 0 ? data : *object, npc < 0);
    if (feet.x < 0 || feet.y < 0 || feet.x + feet.w > width * tile || feet.y + feet.h > height * tile)
        return false;
    const int cell = index(int(point.x / tile), int((feet.y + feet.h / 2) / tile));
    if (cell < 0 || layer("floor").at("data").at(cell) == 0) return false;
    for (const auto& o : layer("collision").at("objects"))
        if (overlaps(feet, objectRect(o))) return false;
    for (const auto& o : layer("entities").at("objects")) {
        if (&o == object || !o.value("visible", true)) continue;
        if (o.value("type", "") == "door" && property(o, "starts_open") != true
            && overlaps(feet, objectRect(o))) return false;
        if (o.value("type", "") == "character" && property(o, "solid") != false
            && overlaps(feet, feetRect(actorFeet(o), o, false))) return false;
    }
    return npc < 0 || !placementObject(-1) || !overlaps(feet, feetRect(placementPoint(-1), data, true));
}

bool Map::place(int npc, SDL_FPoint point) {
    if (!canPlace(npc, point)) return false;
    const auto before = placementPoint(npc);
    if (before.x == point.x && before.y == point.y) return false;
    auto& object = const_cast<Json&>(*placementObject(npc));
    object["x"] = object.at("x").get<double>() + point.x - before.x;
    object["y"] = object.at("y").get<double>() + point.y - before.y;
    return true;
}

Json Map::rebased(const fs::path& destination) const {
    Json output = data;
    for (size_t i = 0; i < tilesets.size(); ++i)
        output["tilesets"][i]["source"] = utf8(relativeTo(tilesets[i].definition, destination.parent_path()));
    if (destination.parent_path().parent_path() != exploration || !property(data, "vz_editor_exploration").is_null())
        setProperty(output, "vz_editor_exploration", "string",
                    utf8(relativeTo(exploration, destination.parent_path())));
    return output;
}

void Map::saveDetails(const fs::path& destination, const Json& output) {
    const auto path = detailsPath(destination);
    if (diskStamp(path) != detailsVersion_)
        throw std::runtime_error("Детали изменились на диске. Откройте актуальную карту перед сохранением.");
    const bool exists = fs::exists(path);
    const Json prior = exists ? readJson(path) : Json{{"format", detailsFormat}, {"version", 1},
        {"map", utf8(destination.stem())}, {"changes", Json::object()}};
    if (prior.at("format") != detailsFormat || prior.at("version") != 1 ||
        prior.at("map") != utf8(destination.stem()) || !prior.at("changes").is_object())
        throw std::runtime_error("Файл деталей имеет неизвестный формат.");
    auto details = prior;
    auto& changes = details.at("changes");
    const auto original = readJson(destination);
    for (const auto& layer : original.at("layers")) {
        const bool lights = layer.at("name") == "lights";
        if (!lights && layer.at("name") != "props_depth") continue;
        const auto& before = layer.at("objects");
        const auto& current = this->layer(layer.at("name").get<std::string>()).at("objects");
        for (size_t i = 0; i < current.size(); ++i) {
            const auto& obj = current.at(i);
            const auto& id = property(obj, "vz_detail_id");
            if (!id.is_string()) continue;
            const auto& previous = before.at(i);
            if (property(previous, "vz_detail_id") != id)
                throw std::runtime_error("Объекты карты изменились. Откройте её снова.");
            const auto identifier = id.get<std::string>();
            auto change = changes.value(identifier, Json::object());
            for (const auto& [axis, offset, base] : {std::tuple{"x", "dx", "vz_detail_base_x"},
                                                     std::tuple{"y", "dy", "vz_detail_base_y"}}) {
                if (obj.at(axis) == previous.at(axis)) continue;
                const double value = obj.at(axis).get<double>() - property(obj, base).get<double>();
                if (value == 0) change.erase(offset); else change[offset] = value;
            }
            if (lights)
                for (const auto* key : {"color", "radius", "intensity"})
                    if (property(obj, key) != property(previous, key)) change[key] = property(obj, key);
            if (change.empty()) changes.erase(identifier); else changes[identifier] = std::move(change);
        }
    }
    if (prior != details) writeJson(path, details);
    try {
        writeJson(destination, output);
    } catch (...) {
        if (prior != details) {
            if (exists) writeJson(path, prior);
            else fs::remove(path);
            detailsVersion_ = diskStamp(path);
        }
        throw;
    }
    detailsVersion_ = diskStamp(path);
}

void Map::saveDraft(const fs::path& destination) const {
    auto output = rebased(fs::absolute(destination).lexically_normal());
    setProperty(output, draftSource, "string", utf8(file));
    setProperty(output, draftVersion, "string", diskVersion_);
    writeJson(destination, output);
}

void Map::save(fs::path destination) {
    if (destination.extension() != ".tmj") destination += ".tmj";
    destination = fs::absolute(destination).lexically_normal();
    std::error_code error;
    const bool sameFile = destination == file || fs::equivalent(destination, file, error);
    if (sameFile && (diskVersion_.empty() || diskStamp(file) != diskVersion_))
        throw std::runtime_error("Исходная карта изменилась или недоступна. Сохраните карту под другим именем.");
    auto output = rebased(destination);
    if (sameFile && managedDetails()) saveDetails(destination, output);
    else writeJson(destination, output);
    file = std::move(destination);
    data = std::move(output);
    diskVersion_ = diskStamp(file);
}

} // namespace editor
