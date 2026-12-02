#include "map.h"
#include "engine/location_paths.h"

#include <SDL3/SDL_main.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <deque>
#include <map>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <unordered_map>

namespace editor {
namespace {

constexpr SDL_Color background{22, 24, 29, 255};
constexpr SDL_Color panel{31, 34, 41, 255};
constexpr SDL_Color buttonBg{44, 48, 57, 255};
constexpr SDL_Color border{62, 67, 78, 255};
constexpr SDL_Color light{236, 234, 224, 255};
constexpr SDL_Color muted{168, 172, 182, 255};
constexpr SDL_Color accent{237, 191, 114, 255};
constexpr SDL_Color danger{245, 139, 128, 255};
constexpr std::array roomNames{"mansion_courtyard_320.tmj", "mansion_courtyard_attic_320.tmj",
                               "mansion_courtyard_passage_320.tmj"};
constexpr int topBar = 61, gap = 12, sidebar = 252, statusBar = 32, paletteCell = 36;
constexpr int paletteColumns = 6;
constexpr SDL_DialogFileFilter mapFilter{"Карты Tiled (.tmj)", "tmj"};

enum class Tool { Furniture, WallObjects, Lights, Wall, Tile, Characters };
enum class Drag { None, Pan, Furniture, Light, Brush };
enum class FileAction { Open, Copy, Recovery };

struct DialogReply {
    FileAction action;
    std::string path, error;
};

struct Dialog {
    std::mutex mutex;
    std::optional<DialogReply> reply;
    FileAction action{};
    std::string start;

    static void SDLCALL callback(void* context, const char* const* paths, int) {
        auto& self = *static_cast<Dialog*>(context);
        std::lock_guard lock(self.mutex);
        auto& reply = self.reply.emplace(DialogReply{self.action, {}, {}});
        if (!paths) reply.error = SDL_GetError();
        else if (*paths) reply.path = *paths;
    }
};

float number(const Json& value, float fallback = 0.f) {
    return value.is_number() ? value.get<float>() : fallback;
}

SDL_Color lightColor(const Json& object) {
    const auto& value = property(object, "color");
    if (value.is_string()) {
        const auto& hex = value.get_ref<const std::string&>();
        unsigned rgb = 0;
        if (hex.size() == 7 && hex[0] == '#') {
            const auto result = std::from_chars(hex.data() + 1, hex.data() + hex.size(), rgb, 16);
            if (result.ec == std::errc{} && result.ptr == hex.data() + hex.size())
                return {Uint8(rgb >> 16), Uint8(rgb >> 8), Uint8(rgb), 255};
        }
    }
    return accent;
}

bool contains(SDL_FRect r, float x, float y) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

std::string layerLabel(const std::string& name) {
    if (name == "floor") return "Пол";
    if (name == "carpets") return "Ковры";
    if (name == "props_back") return "Задний декор";
    if (name == "props_front") return "Передний декор";
    if (name == "overhead") return "Верхний декор";
    return name;
}

fs::path findAsset(const fs::path& suffix) {
    fs::path workspace;
    if (const char* env = SDL_getenv("VZ_ASSETS"); env && *env) workspace = pathFromUtf8(env);
    else workspace = vz::location_paths::configured_assets();
    if (!workspace.empty() && (suffix.parent_path() == "exploration/rooms"
        || fs::is_regular_file(workspace / suffix))) return workspace / suffix;
    const auto base = pathFromUtf8(SDL_GetBasePath() ? SDL_GetBasePath() : "");
    const std::array candidates{base / "assets", base / "../Resources/assets",
                                base / "../assets", base / "../../assets", base / "../../../assets",
                                fs::current_path() / "assets", pathFromUtf8(VZ_EDITOR_ASSETS)};
    for (const auto& candidate : candidates)
        if (!candidate.empty() && fs::is_regular_file(candidate / suffix)) return candidate / suffix;
    return {};
}

class App {
public:
    App(SDL_Window* window, SDL_Renderer* renderer, TTF_Font* font, TTF_Font* small)
        : window_(window), renderer_(renderer), font_(font), small_(small) {}

    bool open(const fs::path& path, bool recover = false);
    void event(const SDL_Event& e);
    bool running = true;
    void frame();

private:
    struct History {
        Map::State state;
        unsigned version;
    };
    struct Label {
        Texture texture;
        float w, h;
    };
    SDL_Window* window_;
    SDL_Renderer* renderer_;
    TTF_Font* font_;
    TTF_Font* small_;
    std::unique_ptr<Map> map_;
    std::unordered_map<std::string, Label> labels_;
    std::map<fs::path, Texture> sprites_;
    std::deque<History> undo_, redo_;
    std::optional<Map::State> stroke_;
    bool changed_ = false, erase_ = false, grid_ = true, collisions_ = false;
    bool dialogOpen_ = false;
    Dialog dialog_;
    unsigned revision_ = 0, version_ = 0, saved_ = 0;
    fs::path draft_;
    unsigned draftVersion_ = 0;
    Tool tool_ = Tool::Wall;
    Drag drag_ = Drag::None;
    int w_ = 1200, h_ = 800;
    int layer_ = 0, set_ = 0, tileGid_ = 0, paletteRow_ = 0, material_ = 0;
    int furniture_ = -1, light_ = -1, repair_ = -1, dx_ = 0, dy_ = 0;
    int placement_ = -1;
    std::vector<int> npcIndices_;
    int lastX_ = 0, lastY_ = 0;
    Wall wall_{};
    std::vector<int> companions_;
    float mx_ = 0, my_ = 0, originX_ = 0, originY_ = 0, scale_ = 1;
    float startX_ = 0, startY_ = 0;
    std::string status_ = "Откройте карту .tmj";
    bool error_ = false;

    bool managed() const { return map_ && map_->managedDetails(); }
    SDL_FRect canvas() const { return {gap, topBar, float(w_ - sidebar - 2 * gap), float(h_ - topBar - statusBar)}; }
    SDL_FRect panelBox() const { return {float(w_ - sidebar), topBar, float(sidebar - gap), canvas().h}; }
    SDL_FRect paletteBox() const {
        const auto p = panelBox();
        return {p.x + gap, p.y + (tool_ == Tool::Wall ? 317.f : 158.f), paletteColumns * paletteCell,
                std::max(0.f, p.h - (tool_ == Tool::Wall ? 332.f : 173.f))};
    }
    SDL_FRect draftButton() const { return {float(w_ - 127), float(h_ - 32), 115, 29}; }
    SDL_FRect screen(SDL_FRect r) const {
        return {originX_ + r.x * scale_, originY_ + r.y * scale_, r.w * scale_, r.h * scale_};
    }
    std::pair<int, int> cell(float x, float y) const {
        return {int(std::floor((x - originX_) / (map_->tile * scale_))),
                int(std::floor((y - originY_) / (map_->tile * scale_)))};
    }
    void color(SDL_Color c) { SDL_SetRenderDrawColor(renderer_, c.r, c.g, c.b, c.a); }
    void fill(SDL_FRect r, SDL_Color c) { color(c); SDL_RenderFillRect(renderer_, &r); }
    void outline(SDL_FRect r, SDL_Color c) { color(c); SDL_RenderRect(renderer_, &r); }
    void text(float x, float y, const std::string& value, SDL_Color c = light, bool small = false);
    bool button(SDL_FRect rect, const std::string& title, bool active = false);
    void tile(int gid, SDL_FRect destination);
    void sprite(const Json& o, SDL_FRect destination);
    void drawMap();
    void drawLights();
    void drawPanel();
    void drawPlacements();
    void drawPalette();
    void drawTop();
    bool toolbar(float x, float y);
    bool panelClick(float x, float y);
    void cycleTileset(int direction);
    void selectTool(Tool tool);
    void center();
    void save(const fs::path& path);
    bool updateDraft();
    bool clearDraft();
    bool confirmClose();
    void showDialog(FileAction action);
    void pollDialog();
    void status(std::string value, bool error = false) { status_ = std::move(value); error_ = error; }
    void syncTitle();
    void commit();
    void history(bool redo);
    void mapDown(Uint8 button);
    void mapMove(float xrel, float yrel);
    void mapUp(Uint8 button);
    void finishDrag();
    bool brush(int x, int y);
    SDL_FPoint cursorPlacement() const;
    void key(const SDL_KeyboardEvent& e);
};

fs::path draftDirectory() {
    const std::unique_ptr<char, decltype(&SDL_free)> pref(SDL_GetPrefPath("LockedVN", "TileEditor"), SDL_free);
    if (!pref) throw std::runtime_error("Недоступна папка автосохранения: " + std::string(SDL_GetError()));
    const auto directory = pathFromUtf8(pref.get()) / "recovery";
    fs::create_directories(directory);
    return directory;
}

bool App::open(const fs::path& path, bool recover) {
    if (path.empty()) return false;
    try {
        auto next = std::make_unique<Map>(renderer_, path, recover);
        map_ = std::move(next);
        sprites_.clear();
        undo_.clear();
        redo_.clear();
        saved_ = ++revision_;
        version_ = recover ? ++revision_ : saved_;
        draft_ = recover ? fs::absolute(path).lexically_normal() : fs::path{};
        draftVersion_ = recover ? version_ : 0;
        paletteRow_ = layer_ = set_ = material_ = 0;
        furniture_ = light_ = -1;
        companions_.clear();
        tool_ = managed() ? Tool::Furniture : Tool::Wall;
        placement_ = -1;
        npcIndices_ = map_->npcIndices();
        tileGid_ = map_->tilesets.empty() ? 0 : map_->tilesets.front().first;
        wall_ = map_->materials.empty() ? Wall{} : map_->materials.front();
        center();
        syncTitle();
        status(recover ? "Черновик открыт. Сохраните карту, чтобы применить правки." :
               "F1 — 1-й этаж  ·  F2 — 2-й этаж  ·  F3 — подземелье  ·  F5 — перечитать карту");
        return true;
    } catch (const std::exception& e) {
        SDL_Log("%s", e.what());
        status(e.what(), true);
        return false;
    }
}

void App::syncTitle() {
    std::string title = "Детальный редактор";
    if (map_) {
        title += " · " + utf8(map_->file.filename());
        const auto& revision = property(map_->data, "vz_plan_revision");
        if (managed() && revision.is_string()) title += " · " + revision.get<std::string>();
    }
    if (version_ != saved_) title += " *";
    SDL_SetWindowTitle(window_, title.c_str());
}

void App::save(const fs::path& path) {
    if (!map_) return;
    finishDrag();
    if (path == map_->file && version_ == saved_) {
        status("Все изменения сохранены");
        return;
    }
    try {
        map_->save(path);
        saved_ = version_;
        syncTitle();
        status(managed() ? "Детали сохранены для следующей сборки" : "Сохранено · " + utf8(map_->file.filename()));
        if (draft_ == map_->file) {
            draft_.clear();
            draftVersion_ = 0;
        } else clearDraft();
    } catch (const std::exception& e) { status(e.what(), true); }
}

bool App::clearDraft() {
    if (draft_.empty()) return true;
    std::error_code error;
    fs::remove(draft_, error);
    if (error) {
        status("Не удалось удалить прежний черновик: " + error.message(), true);
        return false;
    }
    draft_.clear();
    draftVersion_ = 0;
    return true;
}

bool App::updateDraft() {
    if (!map_) return true;
    if (version_ == saved_) return clearDraft();
    try {
        if (!draft_.empty() && draftVersion_ == version_ && fs::is_regular_file(draft_)) return true;
        if (draft_.empty()) {
            char date[32]{};
            SDL_Time timestamp;
            SDL_DateTime local;
            if (SDL_GetCurrentTime(&timestamp) && SDL_TimeToDateTime(timestamp, &local, true)) {
                SDL_snprintf(date, sizeof date, "%04d-%02d-%02d_%02d-%02d-%02d_",
                             local.year, local.month, local.day, local.hour, local.minute, local.second);
            }
            const auto name = utf8(map_->file.stem()) + "_" + date +
                              std::to_string(SDL_GetPerformanceCounter()) + ".tmj";
            draft_ = draftDirectory() / pathFromUtf8(name);
        }
        map_->saveDraft(draft_);
        draftVersion_ = version_;
        return true;
    } catch (const std::exception& e) {
        status("Автосохранение: " + std::string(e.what()), true);
        return false;
    }
}

bool App::confirmClose() {
    finishDrag();
    if (version_ == saved_) return true;
    const SDL_MessageBoxButtonData buttons[]{{SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Остаться"},
        {0, 1, "Оставить черновик"}, {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 2, "Сохранить карту"}};
    const SDL_MessageBoxData dialog{SDL_MESSAGEBOX_WARNING, window_, "Несохранённые изменения",
        "Как сохранить изменения перед закрытием карты?", 3, buttons, nullptr};
    int choice = 0;
    if (!SDL_ShowMessageBox(&dialog, &choice)) return false;
    if (choice == 1) return updateDraft();
    if (choice == 2) save(map_->file);
    return choice == 2 && version_ == saved_;
}

void App::showDialog(FileAction action) {
    if (dialogOpen_ || (action == FileAction::Copy && !map_)) return;
    finishDrag();
    try {
        if (action == FileAction::Recovery) dialog_.start = utf8(draftDirectory());
        else if (!map_) dialog_.start.clear();
        else if (action == FileAction::Open) dialog_.start = utf8(map_->file.parent_path());
        else dialog_.start = utf8(map_->file.parent_path() /
                                  pathFromUtf8(utf8(map_->file.stem()) + "_edited.tmj"));
    } catch (const std::exception& e) {
        status(e.what(), true);
        return;
    }
    dialog_.action = action;
    dialogOpen_ = true;
    const char* location = dialog_.start.empty() ? nullptr : dialog_.start.c_str();
    if (action != FileAction::Copy)
        SDL_ShowOpenFileDialog(Dialog::callback, &dialog_, window_, &mapFilter, 1, location, false);
    else SDL_ShowSaveFileDialog(Dialog::callback, &dialog_, window_, &mapFilter, 1, location);
}

void App::pollDialog() {
    std::optional<DialogReply> reply;
    {
        std::lock_guard lock(dialog_.mutex);
        reply.swap(dialog_.reply);
    }
    if (!reply) return;
    dialogOpen_ = false;
    if (!reply->error.empty()) status(reply->error, true);
    if (reply->path.empty()) return;
    const auto path = pathFromUtf8(reply->path);
    if (reply->action == FileAction::Copy) {
        save(path);
        return;
    }
    bool recover = reply->action == FileAction::Recovery;
    try {
        std::error_code error;
        if (!recover) {
            const auto folder = path.parent_path();
            recover = folder.filename() == "recovery" && fs::equivalent(folder, draftDirectory(), error);
        } else if (!fs::equivalent(path.parent_path(), draftDirectory(), error)) {
            status("Выберите .tmj из папки автосохранения.", true);
            return;
        }
        if (recover && !draft_.empty() && fs::equivalent(path, draft_, error)) {
            status("Этот черновик уже открыт.");
            return;
        }
    } catch (const std::exception& e) {
        status(e.what(), true);
        return;
    }
    if (confirmClose()) open(path, recover);
}

void App::text(float x, float y, const std::string& value, SDL_Color c, bool small) {
    if (value.empty()) return;
    const std::string key = (small ? "s" : "n") + value;
    auto it = labels_.find(key);
    if (it == labels_.end()) {
        if (labels_.size() > 350) labels_.clear();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
            TTF_RenderText_Blended(small ? small_ : font_, value.c_str(), value.size(), {255,255,255,255}),
            SDL_DestroySurface);
        if (!surface) return;
        Texture texture(SDL_CreateTextureFromSurface(renderer_, surface.get()));
        if (!texture) return;
        it = labels_.emplace(key, Label{std::move(texture), float(surface->w), float(surface->h)}).first;
    }
    const auto& label = it->second;
    const SDL_FRect destination{x, y, label.w, label.h};
    SDL_SetTextureColorMod(label.texture.get(), c.r, c.g, c.b);
    SDL_RenderTexture(renderer_, label.texture.get(), nullptr, &destination);
}

bool App::button(SDL_FRect r, const std::string& title, bool active) {
    const bool hover = contains(r, mx_, my_);
    fill(r, active ? SDL_Color{62, 53, 42, 255} : hover ? border : buttonBg);
    if (active) outline(r, accent);
    text(r.x + 9, r.y + 7, title, active ? accent : light, true);
    return hover;
}

void App::tile(int gid, SDL_FRect destination) {
    if (const auto* set = map_->tileset(gid)) {
        const auto source = set->source(gid);
        SDL_RenderTexture(renderer_, set->texture.get(), &source, &destination);
    }
}

void App::sprite(const Json& o, SDL_FRect destination) {
    if (const int gid = o.value("gid", 0)) { tile(gid, destination); return; }
    const auto type = o.value("type", "");
    if (type == "atlas_sprite") {
        const auto* set = map_->tileset(int(number(property(o, "tileset_firstgid"))));
        if (!set) return;
        const SDL_FRect src{number(property(o, "source_x")), number(property(o, "source_y")),
                            number(property(o, "source_width")), number(property(o, "source_height"))};
        SDL_RenderTexture(renderer_, set->texture.get(), &src, &destination);
        return;
    }
    const auto& asset = property(o, type == "door" ? "sprite_closed" : "sprite");
    if (!asset.is_string()) return;
    const auto texture = [&](const Json& source) -> SDL_Texture* {
        const auto path = (map_->exploration / pathFromUtf8(source.get<std::string>())).lexically_normal();
        auto [it, inserted] = sprites_.try_emplace(path);
        if (inserted) it->second = loadTexture(renderer_, path);
        return it->second.get();
    };
    if (auto* base = texture(asset)) {
        const float rise = type == "door" ? number(property(o, "sprite_rise")) : 0.f;
        const float height = o.value("height", destination.h);
        if (height > 0.f && rise > 0.f) {
            const float scaledRise = destination.h * rise / height;
            destination.y -= scaledRise;
            destination.h += scaledRise;
        }
        const SDL_FRect src{0, 0,
            number(property(o, "frame_width"), o.value("width", destination.w)),
            number(property(o, "frame_height"), height + rise)};
        SDL_RenderTexture(renderer_, base, &src, &destination);
        const auto& overlay = property(o, "overlay_sprite");
        if (overlay.is_string())
            if (auto* overlayTexture = texture(overlay))
                SDL_RenderTexture(renderer_, overlayTexture, nullptr, &destination);
        const auto& lock = property(o, "lock_sprite");
        if (type == "door" && lock.is_string())
            if (auto* lockTexture = texture(lock))
                SDL_RenderTexture(renderer_, lockTexture, &src, &destination);
    }
}

void App::center() {
    if (!map_) return;
    const auto c = canvas();
    scale_ = std::clamp(std::min((c.w - 24) / (map_->width * map_->tile),
                                  (c.h - 24) / (map_->height * map_->tile)), 0.125f, 4.f);
    originX_ = c.x + (c.w - map_->width * map_->tile * scale_) / 2;
    originY_ = c.y + (c.h - map_->height * map_->tile * scale_) / 2;
}

void App::drawMap() {
    const auto c = canvas();
    fill(c, {17, 19, 23, 255});
    if (!map_) {
        text(c.x + 26, c.y + 26, "Откройте карту особняка");
        text(c.x + 26, c.y + 53, "Файл .tmj из папки assets/exploration/rooms", muted, true);
        return;
    }
    const SDL_Rect clip{int(c.x), int(c.y), int(c.w), int(c.h)};
    SDL_SetRenderClipRect(renderer_, &clip);
    const int size = map_->tile;
    const auto [l, t] = cell(c.x, c.y);
    const auto [r, b] = cell(c.x + c.w, c.y + c.h);
    const int left = std::max(0, l), top = std::max(0, t);
    const int right = std::min(map_->width - 1, r), bottom = std::min(map_->height - 1, b);
    fill(screen({0, 0, float(map_->width * size), float(map_->height * size)}), {37, 39, 45, 255});
    for (const auto& layer : map_->data.at("layers")) {
        if (!layer.value("visible", true)) continue;
        if (layer.at("type") == "tilelayer") {
            const auto& data = layer.at("data");
            for (int y = top; y <= bottom; ++y)
                for (int x = left; x <= right; ++x) {
                    const int gid = data[map_->index(x, y)];
                    if (gid) tile(gid, screen({float(x * size), float(y * size), float(size), float(size)}));
                }
        } else if (layer.at("name") == "props_depth") {
            struct Item { const Json* object; SDL_FRect bounds; float depth; };
            std::vector<Item> objects;
            const auto add = [&](const Json& o, int x, int y) {
                if (!o.value("visible", true)) return;
                auto rect = objectRect(o);
                rect.x += x;
                rect.y += y;
                const float depth = property(o, "mount") == "ceiling"
                    ? INFINITY : rect.y + rect.h + number(property(o, "depth_offset"));
                objects.push_back({&o, rect, depth});
            };
            const auto& props = layer.at("objects");
            for (int i = 0; i < int(props.size()); ++i)
                add(props[i], i == furniture_ ? dx_ : 0, i == furniture_ ? dy_ : 0);
            for (const auto& entity : map_->layer("entities").at("objects"))
                if (entity.value("type", "") == "door") add(entity, 0, 0);
            if (tool_ == Tool::Characters)
                for (int id : npcIndices_) add(*map_->placementObject(id), 0, 0);
            std::stable_sort(objects.begin(), objects.end(), [](const Item& a, const Item& b) { return a.depth < b.depth; });
            for (const auto& entry : objects) sprite(*entry.object, screen(entry.bounds));
        }
    }
    if (grid_ && size * scale_ >= 6) {
        color({183, 197, 216, 43});
        for (int x = left; x <= right + 1; ++x) {
            const float px = originX_ + x * size * scale_;
            SDL_RenderLine(renderer_, px, originY_ + top * size * scale_, px, originY_ + (bottom + 1) * size * scale_);
        }
        for (int y = top; y <= bottom + 1; ++y) {
            const float py = originY_ + y * size * scale_;
            SDL_RenderLine(renderer_, originX_ + left * size * scale_, py, originX_ + (right + 1) * size * scale_, py);
        }
    }
    if (collisions_) {
        const auto& objects = map_->layer("collision").at("objects");
        for (int i = 0; i < int(objects.size()); ++i) {
            auto rect = objectRect(objects[i]);
            if (std::ranges::find(companions_, i) != companions_.end()) { rect.x += dx_; rect.y += dy_; }
            fill(screen(rect), {255, 97, 87, 67});
        }
    }
    if (tool_ == Tool::Wall && size * scale_ >= 6) {
        for (int y = top; y <= bottom; ++y)
            for (int x = left; x <= right; ++x) {
                const auto i = map_->index(x, y);
                if (map_->contour(i).top)
                    fill(screen({float(x * size), float(y * size), float(size), float(size)}), {237, 191, 114, 50});
            }
    }
    if (furniture_ >= 0) {
        auto rect = objectRect(map_->layer("props_depth").at("objects").at(furniture_));
        rect.x += dx_;
        rect.y += dy_;
        outline(screen(rect), accent);
    }
    if (contains(c, mx_, my_) && (tool_ == Tool::Wall || tool_ == Tool::Tile)) {
        const auto [x, y] = cell(mx_, my_);
        if (const int i = map_->index(x, y); i >= 0) {
            const auto rect = screen({float(x * size), float(y * size), float(size), float(size)});
            outline(rect, accent);
            if (tool_ == Tool::Wall && wall_.lower && y + 2 < map_->height)
                outline({rect.x, rect.y + rect.h, rect.w, rect.h * 2}, {237, 191, 114, 105});
        }
    }
    if (tool_ == Tool::Lights) drawLights();
    if (tool_ == Tool::Characters) drawPlacements();
    SDL_SetRenderClipRect(renderer_, nullptr);
}

void App::drawLights() {
    const auto& objects = map_->layer("lights").at("objects");
    for (int i = 0; i < int(objects.size()); ++i) {
        const auto& object = objects[i];
        if (!object.value("visible", true) || property(object, "vz_detail_kind") != "light") continue;
        const auto pos = objectRect(object);
        const bool selected = i == light_;
        const auto point = screen({pos.x + (selected ? dx_ : 0), pos.y + (selected ? dy_ : 0), 0, 0});
        auto ink = lightColor(object);
        if (selected) {
            const float radius = scale_ * number(property(object, "radius"), 48.f);
            std::array<SDL_FPoint, 65> ring;
            for (size_t j = 0; j < ring.size(); ++j) {
                const float angle = 6.2831853f * j / (ring.size() - 1);
                ring[j] = {point.x + radius * std::cos(angle), point.y + radius * std::sin(angle)};
            }
            color(ink);
            SDL_RenderLines(renderer_, ring.data(), int(ring.size()));
            outline({point.x - 8, point.y - 8, 16, 16}, light);
        }
        fill({point.x - 4, point.y - 4, 8, 8}, ink);
        outline({point.x - 5, point.y - 5, 10, 10}, background);
    }
}

SDL_FPoint App::cursorPlacement() const {
    if (SDL_GetModState() & SDL_KMOD_ALT)
        return {std::round((mx_ - originX_) / scale_), std::round((my_ - originY_) / scale_)};
    const auto [x, y] = cell(mx_, my_);
    return {(x + .5f) * map_->tile, (y + .75f) * map_->tile};
}

void App::drawPlacements() {
    const auto mark = [&](const SDL_FPoint& p, SDL_Color ink, bool selected) {
        const auto center = screen({p.x, p.y, 0, 0});
        fill({center.x - 4, center.y - 4, 8, 8}, ink);
        outline({center.x - 5, center.y - 5, 10, 10}, background);
        if (selected) outline({center.x - 8, center.y - 8, 16, 16}, ink);
    };
    for (int id : npcIndices_)
        mark(map_->placementPoint(id), {151, 213, 227, 255}, id == placement_);
    if (map_->placementObject(-1)) mark(map_->placementPoint(-1), accent, placement_ < 0);
    if (contains(canvas(), mx_, my_) && map_->placementObject(placement_)) {
        const auto point = cursorPlacement();
        const auto center = screen({point.x, point.y, 0, 0});
        outline({center.x - 9, center.y - 9, 18, 18},
                map_->canPlace(placement_, point) ? accent : danger);
    }
}

void App::drawPalette() {
    if (map_->tilesets.empty()) return;
    const auto rect = paletteBox();
    if (rect.h < paletteCell) return;
    const auto& set = map_->tilesets[set_];
    const int rows = int(rect.h) / paletteCell;
    for (int i = 0; i < rows * paletteColumns; ++i) {
        const int id = i + paletteRow_ * paletteColumns;
        if (id >= set.count) break;
        const int gid = id + set.first;
        const SDL_FRect slot{rect.x + (i % paletteColumns) * paletteCell,
                             rect.y + (i / paletteColumns) * paletteCell, 34, 34};
        fill(slot, buttonBg);
        tile(gid, {slot.x + 3, slot.y + 3, 28, 28});
        if (gid == tileGid_) outline(slot, accent);
    }
}

void App::drawPanel() {
    auto p = panelBox();
    fill(p, panel);
    const float x = p.x + 12, y = p.y;
    if (!map_) return;
    if (tool_ == Tool::Characters) {
        text(x, y + 15, "Старт и NPC");
        text(x, y + 46, "Выберите персонажа и место.", muted, true);
        text(x, y + 68, "Alt — точность до пикселя.", muted, true);
        if (map_->placementObject(-1))
            button({x, y + 105, 214, 30}, "Игрок · точка старта", placement_ < 0);
        else text(x, y + 111, "На карте нет точки старта.", muted, true);
        const int rows = std::max(0, int((p.h - 153) / 35));
        for (int row = 0; row < rows && paletteRow_ + row < int(npcIndices_.size()); ++row) {
            const int id = npcIndices_[paletteRow_ + row];
            const auto& npc = *map_->placementObject(id);
            const auto& title = property(npc, "display_name");
            button({x, y + 145 + row * 35, 214, 30},
                   title.is_string() ? title.get<std::string>() : npc.value("name", "NPC"), id == placement_);
        }
        return;
    }
    if (tool_ == Tool::Lights) {
        text(x, y + 15, "Источники света");
        text(x, y + 47, "Перетащите точку света.", muted, true);
        if (light_ >= 0) {
            const auto& o = map_->layer("lights").at("objects").at(light_);
            text(x, y + 81, "Настройки источника", accent);
            const auto ink = lightColor(o);
            const std::array values{
                std::to_string(int(number(property(o, "radius"), 48.f))) + " px",
                std::to_string(number(property(o, "intensity"), 1.f)).substr(0, 4),
                std::to_string(ink.r), std::to_string(ink.g), std::to_string(ink.b)};
            constexpr std::array names{"Радиус", "Яркость", "Красный", "Зелёный", "Синий"};
            for (int i = 0; i < int(names.size()); ++i) {
                const float row = y + 116 + 38 * i;
                text(x, row + 6, names[i], muted, true);
                button({x + 88, row, 30, 30}, "−");
                text(x + 124, row + 6, values[i], light, true);
                button({x + 184, row, 30, 30}, "+");
            }
            fill({x, y + 315, 214, 18}, ink);
        }
        return;
    }
    if (tool_ == Tool::Furniture || tool_ == Tool::WallObjects) {
        text(x, y + 15, tool_ == Tool::WallObjects ? "Предметы на стенах" : managed() ? "Предметы на полу" : "Мебель");
        text(x, y + 47, "Перетащите предмет по сетке.", muted, true);
        text(x, y + 70, "Alt — движение по пикселям.", muted, true);
        if (!managed()) text(x, y + 93, "R — повернуть клумбу.", muted, true);
        if (furniture_ >= 0) {
            const auto& o = map_->layer("props_depth").at("objects").at(furniture_);
            const SDL_Rect clip{int(p.x + gap), int(y + 120), int(p.w - gap * 2), 145};
            SDL_SetRenderClipRect(renderer_, &clip);
            text(x, y + 121, o.value("name", "Предмет"), accent);
            if (!companions_.empty()) text(x, y + 147, "С коллизией", muted, true);
            SDL_SetRenderClipRect(renderer_, nullptr);
        }
        return;
    }
    if (tool_ == Tool::Wall) {
        text(x, y + 15, "Контур стены");
        text(x, y + 46, "ЛКМ — провести контур", muted, true);
        text(x, y + 67, "ПКМ — стереть участок", muted, true);
        text(x, y + 88, "Alt + ЛКМ — взять образец", muted, true);
        button({x, y + 119, 30, 30}, "‹");
        button({x + 184, y + 119, 30, 30}, "›");
        text(x + 43, y + 127, map_->materials.empty() || material_ < 0 ? "Свой материал" :
             "Материал " + std::to_string(material_ + 1) + "/" + std::to_string(map_->materials.size()), muted, true);
        int row = 0;
        for (const auto& [title, gid] : {std::pair{"Верх", wall_.top}, {"Стена · ряд 1", wall_.upper}, {"Стена · ряд 2", wall_.lower}}) {
            const float sy = y + 156 + row++ * 35;
            fill({x, sy, 32, 32}, buttonBg);
            if (gid) tile(gid, {x + 1, sy + 1, 30, 30});
            button({x + 40, sy, 174, 30}, title);
        }
    } else {
        text(x, y + 15, "Слой тайлов");
        const auto label = map_->paintLayers.empty() ? "Нет слоя" : layerLabel(map_->paintLayers[layer_]);
        button({x, y + 44, 214, 30}, label + "  ›");
        text(x, y + 86, "Alt + ЛКМ — взять тайл с карты", muted, true);
    }
    const auto palette = paletteBox();
    const float py = palette.y - 36;
    button({x, py, 30, 30}, "‹");
    button({x + 184, py, 30, 30}, "›");
    if (!map_->tilesets.empty()) {
        const SDL_Rect clip{int(x + 37), int(py), 142, 31};
        SDL_SetRenderClipRect(renderer_, &clip);
        text(x + 37, py + 7, map_->tilesets[set_].name, muted, true);
        SDL_SetRenderClipRect(renderer_, nullptr);
    }
    drawPalette();
}

void App::drawTop() {
    fill({0, 0, float(w_), 50}, panel);
    button({12, 10, 87, 30}, "Открыть");
    button({105, 10, 94, 30}, "Сохранить");
    button({205, 10, 73, 30}, "Копия");
    button({297, 10, 86, 30}, managed() ? "1 Пол" : "1 Мебель", tool_ == Tool::Furniture);
    button({389, 10, 85, 30}, managed() ? "2 Стены" : "2 Стена",
           tool_ == Tool::Wall || tool_ == Tool::WallObjects);
    button({480, 10, 83, 30}, managed() ? "3 Свет" : "3 Тайлы",
           tool_ == Tool::Tile || tool_ == Tool::Lights);
    button({582, 10, 68, 30}, "Сетка", grid_);
    button({656, 10, 93, 30}, "Коллизии", collisions_);
    button({755, 10, 77, 30}, "По карте");
    button({838, 10, 58, 30}, "Назад");
    button({902, 10, 58, 30}, "Вперёд");
    if (!managed()) button({972, 10, 123, 30}, "4 Старт и NPC", tool_ == Tool::Characters);
}

void App::frame() {
    pollDialog();
    color(background);
    SDL_RenderClear(renderer_);
    drawTop();
    drawMap();
    drawPanel();
    const SDL_Rect statusClip{gap, h_ - 31, w_ - 280, 30};
    SDL_SetRenderClipRect(renderer_, &statusClip);
    text(gap, float(h_ - 23), status_, error_ ? danger : muted, true);
    SDL_SetRenderClipRect(renderer_, nullptr);
    button(draftButton(), "Черновики", version_ != saved_ && draftVersion_ == version_);
    if (map_) {
        const auto [x, y] = cell(mx_, my_);
        const std::string coord = map_->index(x, y) >= 0 ? std::to_string(x) + ", " + std::to_string(y) + "     " : "";
        text(float(w_ - 259), float(h_ - 23), coord + std::to_string(int(scale_ * 100)) + "%", muted, true);
    }
    SDL_RenderPresent(renderer_);
}

void App::selectTool(Tool tool) {
    finishDrag();
    tool_ = tool;
    furniture_ = light_ = -1;
    companions_.clear();
    paletteRow_ = 0;
    if (tool == Tool::Tile) status("ЛКМ — кисть  ·  ПКМ — ластик  ·  Колесо — масштаб  ·  Пробел + ЛКМ — панорама");
    if (tool == Tool::Wall) status("Верх контура и 2 ряда стены под ним  ·  Колесо — масштаб  ·  Пробел + ЛКМ — панорама");
    if (tool == Tool::Furniture || tool == Tool::WallObjects)
        status("Перетащите предмет  ·  Alt — по пикселям  ·  Пробел + ЛКМ — панорама");
    if (tool == Tool::Lights) status("Выберите или перетащите источник света");
    if (tool == Tool::Characters) status("Выберите игрока или NPC справа и щёлкните по свободной клетке");
}

bool App::toolbar(float x, float y) {
    if (y < 0 || y > 50) return false;
    if (y < 10 || y > 40) return true;
    if (x >= 12 && x < 99) showDialog(FileAction::Open);
    else if (map_ && x >= 105 && x < 199) save(map_->file);
    else if (x >= 205 && x < 278) showDialog(FileAction::Copy);
    else if (x >= 297 && x < 383) selectTool(Tool::Furniture);
    else if (x >= 389 && x < 474) selectTool(managed() ? Tool::WallObjects : Tool::Wall);
    else if (x >= 480 && x < 563) selectTool(managed() ? Tool::Lights : Tool::Tile);
    else if (x >= 582 && x < 650) grid_ = !grid_;
    else if (x >= 656 && x < 749) collisions_ = !collisions_;
    else if (x >= 755 && x < 832) center();
    else if (x >= 838 && x < 896) history(false);
    else if (x >= 902 && x < 960) history(true);
    else if (!managed() && x >= 972 && x < 1095) selectTool(Tool::Characters);
    return true;
}

void App::cycleTileset(int direction) {
    if (map_->tilesets.empty()) return;
    const int count = int(map_->tilesets.size());
    set_ = (set_ + count + direction) % count;
    paletteRow_ = 0;
}

bool App::panelClick(float x, float y) {
    const auto p = panelBox();
    if (!contains(p, x, y)) return false;
    if (!map_) return true;
    const auto palette = paletteBox();
    const float lx = x - p.x - gap, ly = y - p.y;
    if (tool_ == Tool::Lights) {
        if (light_ >= 0 && ly >= 116 && ly < 306 && int(ly - 116) % 38 < 30) {
            const int direction = lx >= 88 && lx < 118 ? -1 : lx >= 184 && lx < 214 ? 1 : 0;
            if (direction) {
                stroke_ = map_->snapshot();
                changed_ = map_->adjustLight(light_, int(ly - 116) / 38, direction);
                commit();
            }
        }
        return true;
    }
    if (tool_ == Tool::Furniture || tool_ == Tool::WallObjects) return true;
    if (tool_ == Tool::Characters) {
        if (lx >= 0 && lx < 214) {
            if (ly >= 105 && ly < 135 && map_->placementObject(-1)) placement_ = -1;
            if (ly >= 145 && ly < p.h - 8) {
                const int slot = paletteRow_ + int(ly - 145) / 35;
                if (slot < int(npcIndices_.size())) placement_ = npcIndices_[slot];
            }
        }
        return true;
    }
    if (y >= palette.y - 36 && y < palette.y - 6) {
        if (lx >= 0 && lx < 30) cycleTileset(-1);
        if (lx >= 184 && lx < 214) cycleTileset(1);
    } else if (contains(palette, x, y) && !map_->tilesets.empty()) {
        const auto& set = map_->tilesets[set_];
        const int row = int(y - palette.y) / paletteCell;
        const int id = (paletteRow_ + row) * paletteColumns + int(x - palette.x) / paletteCell;
        if (row < int(palette.h) / paletteCell && id < set.count) tileGid_ = set.first + id;
    } else if (tool_ == Tool::Tile && ly >= 44 && ly < 74 && lx >= 0 && lx < 214 && !map_->paintLayers.empty()) {
        layer_ = (layer_ + 1) % int(map_->paintLayers.size());
    } else if (tool_ == Tool::Wall && ly >= 119 && ly < 149 && !map_->materials.empty()) {
        const int count = int(map_->materials.size());
        const int direction = lx >= 184 && lx < 214 ? 1 : lx >= 0 && lx < 30 ? -1 : 0;
        if (direction) {
            material_ = material_ < 0 ? (direction > 0 ? 0 : count - 1) :
                        (material_ + count + direction) % count;
            wall_ = map_->materials[material_];
        }
    } else if (tool_ == Tool::Wall && ly >= 156 && ly < 261 && lx >= 40 && lx < 214) {
        int* slots[]{&wall_.top, &wall_.upper, &wall_.lower};
        *slots[int(ly - 156) / 35] = tileGid_;
        material_ = -1;
        status("Тайл из палитры назначен выбранному ряду стены");
    }
    return true;
}

void App::commit() {
    if (changed_) {
        map_->finishWalls();
        undo_.push_back({std::move(*stroke_), version_});
        if (undo_.size() > 24) undo_.pop_front();
        redo_.clear();
        version_ = ++revision_;
        syncTitle();
        updateDraft();
    }
    stroke_.reset();
    changed_ = false;
}

void App::history(bool redo) {
    finishDrag();
    auto& from = redo ? redo_ : undo_;
    auto& to = redo ? undo_ : redo_;
    if (!map_ || from.empty()) return;
    to.push_back({map_->snapshot(), version_});
    History entry = std::move(from.back());
    from.pop_back();
    version_ = entry.version;
    map_->restore(std::move(entry.state));
    furniture_ = light_ = -1;
    companions_.clear();
    syncTitle();
    status(redo ? "Действие повторено" : "Действие отменено");
    updateDraft();
}

bool App::brush(int x, int y) {
    const int i = map_->index(x, y);
    if (i < 0) return false;
    if (tool_ == Tool::Wall) return map_->wall(i, wall_, erase_);
    if (map_->paintLayers.empty()) return false;
    return map_->paint(map_->paintLayers[layer_], i, erase_ ? 0 : tileGid_);
}

void App::mapDown(Uint8 button) {
    if (drag_ != Drag::None) return;
    if (button == SDL_BUTTON_LEFT) {
        if (contains(draftButton(), mx_, my_)) {
            showDialog(FileAction::Recovery);
            return;
        }
        if (toolbar(mx_, my_) || panelClick(mx_, my_)) return;
    }
    if (!map_ || !contains(canvas(), mx_, my_)) return;
    if (button == SDL_BUTTON_MIDDLE || (button == SDL_BUTTON_LEFT && SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_SPACE])) {
        drag_ = Drag::Pan;
        SDL_CaptureMouse(true);
        return;
    }
    if (button != SDL_BUTTON_LEFT && button != SDL_BUTTON_RIGHT) return;
    const auto [x, y] = cell(mx_, my_);
    const int i = map_->index(x, y);
    if (i < 0) return;
    if (tool_ == Tool::Characters) {
        if (button != SDL_BUTTON_LEFT || !map_->placementObject(placement_)) return;
        const auto point = cursorPlacement();
        if (!map_->canPlace(placement_, point)) {
            status("Точка занята или находится за пределами пола.", true);
            return;
        }
        stroke_ = map_->snapshot();
        changed_ = map_->place(placement_, point);
        if (changed_) status(placement_ < 0 ? "Точка старта игрока перемещена" : "Позиция NPC перемещена");
        commit();
        return;
    }
    if (tool_ == Tool::Lights) {
        if (button != SDL_BUTTON_LEFT) return;
        light_ = map_->pickDetail("light", (mx_ - originX_) / scale_, (my_ - originY_) / scale_, 10 / scale_);
        if (light_ >= 0) {
            stroke_ = map_->snapshot();
            drag_ = Drag::Light;
            startX_ = mx_;
            startY_ = my_;
        }
    } else if (tool_ == Tool::Furniture || tool_ == Tool::WallObjects) {
        if (button != SDL_BUTTON_LEFT) return;
        const float px = (mx_ - originX_) / scale_, py = (my_ - originY_) / scale_;
        furniture_ = managed() ? map_->pickDetail(tool_ == Tool::WallObjects ? "wall" : "floor", px, py)
                               : map_->pickFurniture(px, py);
        companions_.clear();
        if (furniture_ >= 0) {
            companions_ = map_->companions(furniture_);
            repair_ = map_->repairControl(furniture_);
            stroke_ = map_->snapshot();
            drag_ = Drag::Furniture;
            startX_ = mx_;
            startY_ = my_;
        }
    } else if (button == SDL_BUTTON_LEFT && (SDL_GetModState() & SDL_KMOD_ALT)) {
        if (tool_ == Tool::Wall) {
            const auto material = map_->contour(map_->contourAt(i));
            if (material.top && material.upper && material.lower) {
                wall_ = material;
                material_ = -1;
                status("Материал стены взят с карты");
            } else status("Выберите участок с двумя видимыми рядами стены", true);
        } else if (!map_->paintLayers.empty()) {
            const int gid = map_->layer(map_->paintLayers[layer_]).at("data").at(i);
            if (const auto* set = map_->tileset(gid)) {
                tileGid_ = gid;
                set_ = int(set - map_->tilesets.data());
                paletteRow_ = (gid - set->first) / paletteColumns;
                status("Тайл взят с карты");
            }
        }
        return;
    } else {
        if (tool_ == Tool::Wall && button == SDL_BUTTON_LEFT && (!wall_.top || !wall_.upper || !wall_.lower)) {
            status("Выберите тайлы для верха и двух рядов стены в палитре", true);
            return;
        }
        erase_ = button == SDL_BUTTON_RIGHT;
        stroke_ = map_->snapshot();
        drag_ = Drag::Brush;
        lastX_ = x;
        lastY_ = y;
        changed_ = brush(x, y);
    }
    if (drag_ != Drag::None) SDL_CaptureMouse(true);
}

void App::mapMove(float xrel, float yrel) {
    if (!map_) return;
    if (drag_ == Drag::Pan) { originX_ += xrel; originY_ += yrel; }
    if (drag_ == Drag::Furniture || drag_ == Drag::Light) {
        const int step = (drag_ == Drag::Light || (SDL_GetModState() & SDL_KMOD_ALT)) ? 1 : map_->tile;
        dx_ = int(std::round((mx_ - startX_) / (scale_ * step))) * step;
        dy_ = int(std::round((my_ - startY_) / (scale_ * step))) * step;
    }
    if (drag_ != Drag::Brush) return;
    const auto c = canvas();
    const auto [tx, ty] = cell(std::clamp(mx_, c.x, c.x + c.w - 1), std::clamp(my_, c.y, c.y + c.h - 1));
    const int targetX = std::clamp(tx, 0, map_->width - 1);
    const int targetY = std::clamp(ty, 0, map_->height - 1);
    const int dX = std::abs(targetX - lastX_), dY = std::abs(targetY - lastY_);
    const int sX = targetX > lastX_ ? 1 : -1, sY = targetY > lastY_ ? 1 : -1;
    int stepsX = 0, stepsY = 0;
    while (stepsX < dX || stepsY < dY) {
        if (stepsY == dY || (stepsX < dX && (2 * stepsX + 1) * dY <= (2 * stepsY + 1) * dX)) {
            lastX_ += sX;
            ++stepsX;
        } else {
            lastY_ += sY;
            ++stepsY;
        }
        changed_ = brush(lastX_, lastY_) || changed_;
    }
}

void App::finishDrag() {
    if (drag_ == Drag::None) return;
    if (drag_ == Drag::Furniture) {
        changed_ = map_->moveFurniture(furniture_, companions_, repair_, dx_, dy_);
        if ((dx_ || dy_) && !changed_)
            status(tool_ == Tool::WallObjects ? "Здесь нет поверхности для крепления" :
                   "Здесь нельзя разместить предмет", true);
    } else if (drag_ == Drag::Light) {
        changed_ = map_->moveLight(light_, dx_, dy_);
        if ((dx_ || dy_) && !changed_) status("Источник света выходит за пределы карты", true);
    }
    dx_ = dy_ = 0;
    drag_ = Drag::None;
    if (stroke_) commit();
    SDL_CaptureMouse(false);
}

void App::mapUp(Uint8 button) {
    if (drag_ == Drag::Pan && (button == SDL_BUTTON_LEFT || button == SDL_BUTTON_MIDDLE)) finishDrag();
    if ((drag_ == Drag::Furniture || drag_ == Drag::Light) && button == SDL_BUTTON_LEFT) finishDrag();
    if (drag_ == Drag::Brush && button == (erase_ ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT)) finishDrag();
}

void App::key(const SDL_KeyboardEvent& e) {
    if (e.repeat || dialogOpen_) return;
    const bool command = (e.mod & (SDL_KMOD_GUI | SDL_KMOD_CTRL)) != 0;
    const bool shift = (e.mod & SDL_KMOD_SHIFT) != 0;
    if (command) {
        if (e.key == SDLK_O) showDialog(shift ? FileAction::Recovery : FileAction::Open);
        if (e.key == SDLK_S && shift) showDialog(FileAction::Copy);
        if (e.key == SDLK_S && !shift && map_) save(map_->file);
        if (e.key == SDLK_Z) history(shift);
        if (e.key == SDLK_Y) history(true);
        return;
    }
    if (e.key == SDLK_1) selectTool(Tool::Furniture);
    if (e.key == SDLK_2) selectTool(managed() ? Tool::WallObjects : Tool::Wall);
    if (e.key == SDLK_3) selectTool(managed() ? Tool::Lights : Tool::Tile);
    if (e.key == SDLK_4 && !managed()) selectTool(Tool::Characters);
    if (e.key == SDLK_G) grid_ = !grid_;
    if (e.key == SDLK_C) collisions_ = !collisions_;
    if (e.key == SDLK_F) center();
    if (e.key == SDLK_R && map_ && !managed() && tool_ == Tool::Furniture && furniture_ >= 0 && drag_ == Drag::None) {
        stroke_ = map_->snapshot();
        try {
            switch (map_->rotateFurniture(furniture_)) {
                case Rotation::Applied:
                    changed_ = true;
                    status("Клумба повёрнута");
                    break;
                case Rotation::Blocked:
                    status("Для поворота нужно свободное место и коллизия клумбы", true);
                    break;
                case Rotation::Unsupported:
                    status("У предмета нет второго ракурса", true);
                    break;
            }
        } catch (const std::exception& error) {
            map_->restore(std::move(*stroke_));
            status(error.what(), true);
        }
        commit();
    }
    if (e.key >= SDLK_F1 && e.key <= SDLK_F3 && confirmClose()) {
        const auto asset = findAsset(fs::path("exploration/rooms") / roomNames[e.key - SDLK_F1]);
        if (asset.empty()) status("Карта двора отсутствует рядом с редактором", true);
        else open(asset);
    }
    if (e.key == SDLK_F5 && map_ && confirmClose()) {
        const auto path = map_->file;
        open(path);
    }
    if (e.key == SDLK_ESCAPE && drag_ != Drag::None) {
        if (stroke_) map_->restore(std::move(*stroke_));
        stroke_.reset();
        changed_ = false;
        dx_ = dy_ = 0;
        drag_ = Drag::None;
        SDL_CaptureMouse(false);
    }
}

void App::event(const SDL_Event& e) {
    if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
        if (!dialogOpen_ && confirmClose()) running = false;
    }
    if (e.type == SDL_EVENT_WINDOW_RESIZED) {
        w_ = e.window.data1;
        h_ = e.window.data2;
    }
    if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST) finishDrag();
    if (dialogOpen_) return;
    if (e.type == SDL_EVENT_KEY_DOWN) key(e.key);
    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        mx_ = e.button.x;
        my_ = e.button.y;
        mapDown(e.button.button);
    }
    if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        mx_ = e.button.x;
        my_ = e.button.y;
        mapUp(e.button.button);
    }
    if (e.type == SDL_EVENT_MOUSE_MOTION) {
        mx_ = e.motion.x;
        my_ = e.motion.y;
        mapMove(e.motion.xrel, e.motion.yrel);
    }
    if (e.type == SDL_EVENT_MOUSE_WHEEL && map_ && drag_ == Drag::None) {
        const float delta = e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -e.wheel.y : e.wheel.y;
        mx_ = e.wheel.mouse_x;
        my_ = e.wheel.mouse_y;
        if (contains(canvas(), mx_, my_)) {
            const float next = std::clamp(scale_ * std::pow(1.19f, delta), 0.1f, 12.f);
            originX_ = mx_ - (mx_ - originX_) * (next / scale_);
            originY_ = my_ - (my_ - originY_) * (next / scale_);
            scale_ = next;
        } else if (tool_ == Tool::Characters && contains(panelBox(), mx_, my_)) {
            const int rows = std::max(1, int((panelBox().h - 153) / 35));
            const int maxRow = std::max(0, int(npcIndices_.size()) - rows);
            paletteRow_ = std::clamp(paletteRow_ - (delta > 0 ? 1 : delta < 0 ? -1 : 0), 0, maxRow);
        } else if ((tool_ == Tool::Wall || tool_ == Tool::Tile) &&
                   contains(panelBox(), mx_, my_) && !map_->tilesets.empty()) {
            const int count = map_->tilesets[set_].count;
            const int maxRow = std::max(0, (count + paletteColumns - 1) / paletteColumns - int(paletteBox().h) / paletteCell);
            paletteRow_ = std::clamp(paletteRow_ - (delta > 0 ? 2 : delta < 0 ? -2 : 0), 0, maxRow);
        }
    }
    if (e.type == SDL_EVENT_DROP_FILE && e.drop.data && confirmClose())
        open(pathFromUtf8(e.drop.data));
}

} // namespace
} // namespace editor

int main(int argc, char** argv) {
    using namespace editor;
    if (!SDL_Init(SDL_INIT_VIDEO) || !TTF_Init()) {
        SDL_Log("Initialization: %s", SDL_GetError());
        return 1;
    }
    int result = 0;
    try {
        std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
            SDL_CreateWindow("Детальный редактор", 1200, 800, SDL_WINDOW_RESIZABLE), SDL_DestroyWindow);
        if (!window) throw std::runtime_error(SDL_GetError());
        SDL_SetWindowMinimumSize(window.get(), 1110, 600);
        std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
            SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
        if (!renderer) throw std::runtime_error(SDL_GetError());
        SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
        const auto path = utf8(findAsset("fonts/Montserrat-Regular.ttf"));
        std::unique_ptr<TTF_Font, decltype(&TTF_CloseFont)> font(TTF_OpenFont(path.c_str(), 17), TTF_CloseFont);
        std::unique_ptr<TTF_Font, decltype(&TTF_CloseFont)> small(TTF_OpenFont(path.c_str(), 13), TTF_CloseFont);
        if (!font || !small) throw std::runtime_error("Не найден fonts/Montserrat-Regular.ttf");
        App app(window.get(), renderer.get(), font.get(), small.get());
        fs::path map;
        int frames = -1;
        for (int i = 1; i < argc; ++i) {
            const std::string_view arg(argv[i]);
            if (arg == "--frames" && i + 1 < argc) frames = std::stoi(argv[++i]);
            else map = pathFromUtf8(arg);
        }
        if (map.empty()) map = findAsset(fs::path("exploration/rooms") / roomNames.front());
        if (!map.empty() && !app.open(map) && frames >= 0) result = 1;
        while (!result && app.running && frames != 0) {
            SDL_Event event;
            if (SDL_WaitEventTimeout(&event, 16)) {
                app.event(event);
                while (SDL_PollEvent(&event)) app.event(event);
            }
            if (app.running) app.frame();
            if (frames > 0) --frames;
        }
    } catch (const std::exception& e) {
        SDL_Log("%s", e.what());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Редактор локаций", e.what(), nullptr);
        result = 1;
    }
    TTF_Quit();
    SDL_Quit();
    return result;
}
