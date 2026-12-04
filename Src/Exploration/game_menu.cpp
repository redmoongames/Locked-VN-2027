#include "Exploration/game_menu.h"

#include <algorithm>
#include <cmath>

#include "Engine/audio.h"
#include "Engine/localization.h"
#include "Engine/location_paths.h"
#include "Engine/preferences.h"
#include "Engine/ui.h"
#include "Exploration/hoshi_repairs.h"
#include "Exploration/pixel_ui.h"
#include "json.hpp"

namespace vz {
namespace {

using Key = App::Key;
using json = nlohmann::json;

constexpr auto artbookPath = "Bonus/locked-artbook.pdf";

bool open_artbook(const Assets& assets) {
  namespace fs = std::filesystem;
  std::error_code error;
  const auto path = fs::absolute(location_paths::from_utf8(assets.path(artbookPath)), error);
  if (error || !fs::is_regular_file(path, error)) return false;

  const auto utf8 = location_paths::utf8(path);
  std::string url = "file://";
#ifdef _WIN32
  if (utf8.starts_with("//")) url = "file:";
#endif
  if (!utf8.starts_with('/')) url += '/';
  constexpr auto hex = "0123456789ABCDEF";
  for (const unsigned char byte : utf8) {
    if ((byte >= 'A' && byte <= 'Z') || (byte >= 'a' && byte <= 'z') ||
        (byte >= '0' && byte <= '9') || byte == '-' || byte == '_' || byte == '.' ||
        byte == '~' || byte == '/' || byte == ':') {
      url += char(byte);
    } else {
      url += '%';
      url += hex[byte >> 4];
      url += hex[byte & 15];
    }
  }
  if (SDL_OpenURL(url.c_str())) return true;
  log_warn("Couldn't open the artbook: %s", SDL_GetError());
  return false;
}

std::filesystem::file_time_type modified(const std::filesystem::path& path) {
  std::error_code error;
  const auto time = std::filesystem::last_write_time(path, error);
  return error ? std::filesystem::file_time_type::min() : time;
}

}  // namespace

GameMenu::GameMenu(App& app, Assets& assets, TextRenderer& text, Audio& audio, Localization& locale,
                   MansionLayout layout, std::string_view windowTitle, int width, int height, bool hoshiFullBody)
    : app_(app), assets_(assets), text_(text), audio_(audio), locale_(locale), layout_(layout),
      windowTitle_(windowTitle), width_(width), height_(height), hoshiFullBody_(hoshiFullBody) {
  const char* overridePath = SDL_getenv("VZ_SETTINGS_SAVE");
  settingsPath_ = overridePath && *overridePath ? overridePath : preferences::path("settings.json");
  load_settings();
  show(Screen::Title);
}

GameMenu::~GameMenu() {
  if (backdrop_) SDL_DestroyTexture(backdrop_);
}

std::unique_ptr<Exploration> GameMenu::make_game() {
  return std::make_unique<Exploration>(app_, assets_, text_, audio_, locale_, windowTitle_,
                                      width_, height_, hoshiFullBody_);
}

bool GameMenu::start_direct(const std::string& spawn) {
  auto game = make_game();
  if (!game->init(spawn, layout_)) return false;
  game_ = std::move(game);
  novel_.reset();
  resume();
  return true;
}

bool GameMenu::start_sprite_room() {
  auto game = make_game();
  if (!game->init_sprite_room()) return false;
  audio_.clear_effects();
  game_ = std::move(game);
  novel_.reset();
  resume();
  return true;
}

void GameMenu::refresh_slots() {
  latest_ = -1;
  const bool courtyard = layout_ == MansionLayout::Courtyard;
  for (int i = 0; i < int(slots_.size()); ++i) {
    auto& slot = slots_[i];
    slot.path = Exploration::save_path(layout_, i);
    HoshiRepairs save;
    slot.status = save.load(slot.path, courtyard, false);
    if (slot.status != SaveStatus::Ready) continue;
    slot.memory = save.memory_orbs();
    slot.stars = save.memory_stars();
    slot.modified = modified(slot.path);
    if (slot.modified == std::filesystem::file_time_type::min()) {
      auto legacy = slot.path;
      legacy += ".routes.json";
      slot.modified = modified(legacy);
    }
    if (latest_ < 0 || slot.modified > slots_[latest_].modified) latest_ = i;
  }
}

void GameMenu::show(Screen screen, int focusSlot) {
  screen_ = screen;
  notice_ = {};
  if (screen == Screen::Title || screen == Screen::Load || screen == Screen::NewGame) refresh_slots();
  const auto options = rows();
  const auto focus = std::find_if(options.begin(), options.end(), [&](const Row& row) {
    return row.enabled && (focusSlot < 0 || row.slot == focusSlot);
  });
  selected_ = focus == options.end() ? 0 : std::size_t(focus - options.begin());
  if (screen == Screen::NewGame && focusSlot < 0) {
    const auto empty = std::find_if(slots_.begin(), slots_.end(), [](const Slot& slot) {
      return slot.status == SaveStatus::Empty;
    });
    if (empty != slots_.end()) selected_ = std::size_t(empty - slots_.begin());
  }
}

void GameMenu::resume() {
  audio_.pause_effects(false);
  screen_ = Screen::Playing;
  notice_ = {};
}

void GameMenu::back() {
  switch (screen_) {
    case Screen::Pause: resume(); break;
    case Screen::Load:
    case Screen::Settings: show(game_ ? Screen::Pause : Screen::Title); break;
    case Screen::NewGame: show(Screen::Title); break;
    case Screen::Confirm: show(Screen::NewGame, replaceSlot_); break;
    default: break;
  }
}

void GameMenu::launch(int slot, bool newGame) {
  auto game = make_game();
  if (!game->start_campaign(layout_, slots_[slot].path, newGame, true)) {
    notice_ = newGame ? source_text("Couldn’t create the save.") : source_text("Couldn’t load the save.");
    return;
  }
  audio_.clear_effects();
  game_ = std::move(game);
  novel_ = game_->novel_scene();
  resume();
}

void GameMenu::return_to_title() {
  audio_.clear_effects();
  audio_.pause_effects(false);
  game_.reset();
  novel_.reset();
  show(Screen::Title);
}

void GameMenu::update_novel() {
  auto& novel = *novel_;
  const auto& frame = app_.frame();
  if (frame.key == Key::Escape) {
    audio_.pause_effects(true);
    show(Screen::Pause);
    return;
  }
  if (!novel.confirm(frame)) return;

  if (!novel.last_line()) {
    auto next = novel.position;
    ++next.line;
    novel.saveError = !game_->save_novel_position(next);
    if (!novel.saveError) novel.position = std::move(next);
    return;
  }
  const auto& destination = novel.choices.empty() ? novel.next : novel.choices[novel.selected].second;
  if (!destination.empty()) {
    auto scene = game_->novel_scene(NovelPosition{destination, 0});
    novel.saveError = !scene || !game_->save_novel_position(scene->position);
    if (!novel.saveError) novel_ = std::move(scene);
    return;
  }
  if (novel.exit == NovelScene::Exit::Title) {
    return_to_title();
    return;
  }
  novel.saveError = !game_->save_novel_position({});
  if (!novel.saveError) {
    novel_.reset();
    game_->sync_keys();
  }
}

App::Canvas GameMenu::canvas() const {
  return screen_ == Screen::Playing && novel_ ? App::Canvas::HighDefinition : App::Canvas::Pixel;
}

std::string GameMenu::scene_description() const {
  if (canvas() == App::Canvas::HighDefinition) return novel_->position.scene + "  ·  1920 × 1080";
  const auto scene = screen_ == Screen::Playing ? game_->map_name() : std::string_view("Menu");
  return std::string(scene) + "  ·  " + std::to_string(width_) + " × " + std::to_string(height_);
}

bool GameMenu::reload_map() {
  return screen_ == Screen::Playing && !novel_ && game_->reload_map();
}

std::optional<bool> GameMenu::toggle_darkness() {
  if (screen_ != Screen::Playing || novel_) return std::nullopt;
  return game_->toggle_darkness();
}

void GameMenu::pause_for_console(bool paused) {
  if (screen_ != Screen::Playing) return;
  audio_.pause_effects(paused);
  if (!paused && !novel_) game_->sync_keys();
}

void GameMenu::load_settings() {
  if (settingsPath_.empty()) return;
  std::size_t size = 0;
  const std::unique_ptr<void, decltype(&SDL_free)> bytes(SDL_LoadFile(settingsPath_.c_str(), &size), SDL_free);
  if (!bytes) return;
  const auto* begin = static_cast<const char*>(bytes.get());
  const auto settings = json::parse(begin, begin + size, nullptr, false);
  if (!settings.is_object()) return;
  if (const auto volume = settings.find("effects_volume"); volume != settings.end() && volume->is_number())
    audio_.set_sfx_volume(volume->get<float>());
  if (const auto fullscreen = settings.find("fullscreen"); fullscreen != settings.end() && fullscreen->is_boolean())
    app_.set_fullscreen(fullscreen->get<bool>());
}

void GameMenu::save_settings() {
  const json settings{{"effects_volume", audio_.sfx_volume()}, {"fullscreen", app_.fullscreen()}};
  if (!preferences::write(settingsPath_, settings.dump(2))) notice_ = source_text("Couldn’t save the settings.");
}

std::vector<GameMenu::Row> GameMenu::rows() const {
  const auto label = [this](Action action, std::string_view source, bool enabled = true) {
    return Row{action, std::string(locale_.get(source)), {}, enabled};
  };
  switch (screen_) {
    case Screen::Title: {
      auto resume = label(Action::Continue, source_text("Continue"), latest_ >= 0);
      if (latest_ >= 0) resume.value = locale_.format(source_text("Slot {0}"), {std::to_string(latest_ + 1)});
      return {std::move(resume), label(Action::NewGame, source_text("New game")), label(Action::Load, source_text("Load")),
              label(Action::Settings, source_text("Settings")), label(Action::SpriteRoom, source_text("Sprite room")),
              label(Action::Artbook, source_text("Artbook (PDF)")),
              label(Action::Exit, source_text("Quit"))};
    }
    case Screen::Pause:
      return {label(Action::Continue, source_text("Continue")), label(Action::Load, source_text("Load")),
              label(Action::Settings, source_text("Settings")), label(Action::Title, source_text("Main menu")),
              label(Action::Exit, source_text("Quit"))};
    case Screen::Load:
    case Screen::NewGame: {
      std::vector<Row> options;
      for (int i = 0; i < int(slots_.size()); ++i) {
        const auto& slot = slots_[i];
        auto name = locale_.format(source_text("Slot {0}"), {std::to_string(i + 1)});
        auto detail = slot.status == SaveStatus::Ready
            ? locale_.format(source_text("Memory {0} · Stars {1}"), {std::to_string(slot.memory), std::to_string(slot.stars)})
            : std::string(locale_.get(slot.status == SaveStatus::Empty ? source_text("Empty") : source_text("Corrupted")));
        options.push_back({Action::Slot, std::move(name), std::move(detail),
                           screen_ == Screen::NewGame || slot.status == SaveStatus::Ready, i});
      }
      options.push_back(label(Action::Back, source_text("Back")));
      return options;
    }
    case Screen::Confirm:
      return {label(Action::Back, source_text("Cancel")), label(Action::Replace, source_text("Overwrite"))};
    case Screen::Settings:
      return {{Action::Language, std::string(locale_.get(source_text("Language"))), std::string(languages[locale_.selected()].name)},
              {Action::Fullscreen, std::string(locale_.get(source_text("Display mode"))),
               std::string(locale_.get(app_.fullscreen() ? source_text("Fullscreen") : source_text("Windowed")))},
              {Action::Volume, std::string(locale_.get(source_text("Sound volume"))),
               std::to_string(int(std::lround(audio_.sfx_volume() * 100))) + "%"},
              label(Action::Back, source_text("Back"))};
    case Screen::Playing: return {};
  }
  return {};
}

void GameMenu::activate(const Row& row, int direction) {
  switch (row.action) {
    case Action::Continue:
      if (game_) resume();
      else if (latest_ >= 0) launch(latest_, false);
      break;
    case Action::NewGame: show(Screen::NewGame); break;
    case Action::Load: show(Screen::Load); break;
    case Action::Settings: show(Screen::Settings); break;
    case Action::SpriteRoom:
      if (!start_sprite_room()) notice_ = source_text("Could not open the sprite room.");
      break;
    case Action::Artbook:
      if (!open_artbook(assets_)) notice_ = source_text("Could not open the artbook.");
      break;
    case Action::Title:
      return_to_title();
      break;
    case Action::Exit: quit_ = true; break;
    case Action::Slot:
      if (screen_ == Screen::Load) {
        launch(row.slot, false);
      } else {
        const auto& path = slots_[row.slot].path;
        HoshiRepairs save;
        if (save.load(path, layout_ == MansionLayout::Courtyard, false) == SaveStatus::Empty) {
          launch(row.slot, true);
        } else {
          replaceSlot_ = row.slot;
          show(Screen::Confirm);
        }
      }
      break;
    case Action::Replace: launch(replaceSlot_, true); break;
    case Action::Back: back(); break;
    case Action::Language: {
      const auto count = int(languages.size());
      locale_.select((locale_.selected() + count + direction) % count);
      SDL_SetWindowTitle(app_.window(), locale_.get(windowTitle_).data());
      break;
    }
    case Action::Fullscreen:
      if (app_.set_fullscreen(!app_.fullscreen())) save_settings();
      else notice_ = source_text("Couldn’t change the display mode.");
      break;
    case Action::Volume: {
      const auto current = int(std::lround(audio_.sfx_volume() * 100));
      audio_.set_sfx_volume(float(std::clamp(current + 10 * direction, 0, 100)) / 100.f);
      save_settings();
      break;
    }
  }
}

void GameMenu::update(float dt) {
  audio_.update(dt);
  const auto& frame = app_.frame();
  if (frame.key == Key::F11) save_settings();
  if (screen_ == Screen::Playing) {
    if (novel_) {
      update_novel();
      return;
    }
    if (frame.key == Key::Escape && !game_->has_open_panel()) {
      audio_.pause_effects(true);
      show(Screen::Pause);
    } else {
      game_->update(dt);
      if (game_->campaign_exit_requested()) {
        return_to_title();
      } else {
        novel_ = game_->novel_scene();
      }
    }
    return;
  }
  if (frame.key == Key::Escape) {
    back();
    return;
  }
  if (frame.key == Key::F10 && screen_ == Screen::Title) {
    show(Screen::Settings);
    return;
  }

  const auto options = rows();
  if (options.empty()) return;
  if (frame.key == Key::Up || frame.key == Key::Down) {
    const int count = int(options.size());
    const int direction = frame.key == Key::Up ? -1 : 1;
    auto index = int(selected_);
    do {
      index = (index + count + direction) % count;
    } while (!options[index].enabled && index != int(selected_));
    if (options[index].enabled) selected_ = index;
    return;
  }

  const Row& current = options[selected_];
  if (current.enabled && frame.key == Key::Enter) {
    notice_ = {};
    activate(current, 1);
  } else if (screen_ == Screen::Settings && !current.value.empty() &&
            (frame.key == Key::Left || frame.key == Key::Right)) {
    notice_ = {};
    activate(current, frame.key == Key::Left ? -1 : 1);
  } else if (frame.click) {
    for (std::size_t i = 0; i < options.size(); ++i) {
      const auto box = row_box(i);
      if (!options[i].enabled || !box.contains(frame.mouseX, frame.mouseY)) continue;
      selected_ = i;
      const auto& row = options[i];
      const float valueX = box.x + box.w - 19 - text_.measure(text_.small(), row.value);
      const bool decrement = screen_ == Screen::Settings && !row.value.empty() &&
                             frame.mouseX >= valueX - 16 && frame.mouseX < valueX;
      notice_ = {};
      activate(row, decrement ? -1 : 1);
      break;
    }
  }
}

Rect GameMenu::panel() const {
  if (screen_ == Screen::Title) return {24, 26, 192, 238};
  const float width = screen_ == Screen::Pause ? 206 : 292;
  const float height = screen_ == Screen::Pause ? 186 : 172;
  return {std::floor((width_ - width) / 2), std::floor((height_ - height) / 2), width, height};
}

Rect GameMenu::row_box(std::size_t index) const {
  const auto box = panel();
  if (screen_ == Screen::Title) return {box.x + 11, box.y + 74 + float(index) * 20, box.w - 22, 19};
  const float first = screen_ == Screen::Confirm ? 77 : 37;
  return {box.x + 11, box.y + first + float(index) * 23, box.w - 22, 21};
}

void GameMenu::draw_backdrop() {
  auto* renderer = app_.renderer();
  if (!backdropAttempted_) {
    backdropAttempted_ = true;
    auto preview = make_game();
    if (preview->init_preview(layout_)) {
      backdrop_ = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, width_, height_);
      if (backdrop_) {
        SDL_SetTextureScaleMode(backdrop_, SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(backdrop_, SDL_BLENDMODE_NONE);
        preview->draw(false);
        SDL_SetRenderTarget(renderer, backdrop_);
        SDL_RenderTexture(renderer, app_.canvas(), nullptr, nullptr);
        SDL_SetRenderTarget(renderer, app_.canvas());
      }
    }
  }
  if (backdrop_) SDL_RenderTexture(renderer, backdrop_, nullptr, nullptr);
  ui::fill(renderer, {0, 0, float(width_), float(height_)}, {9, 12, 22, 75});
}

void GameMenu::draw() {
  auto* renderer = app_.renderer();
  if (screen_ == Screen::Playing) {
    if (novel_) novel_->draw(renderer, assets_, text_, locale_);
    else game_->draw();
    return;
  }
  if (game_ && !novel_) {
    game_->draw();
    ui::fill(renderer, {0, 0, float(width_), float(height_)}, {5, 9, 20, 178});
  } else {
    draw_backdrop();
  }

  const auto box = panel();
  pixel_ui::panel(renderer, box);
  auto* body = text_.body();
  auto* small = text_.small();
  const auto print = [&](TTF_Font* font, std::string_view value, float x, float y, Color color, int scale = 1) {
    text_.draw_line(renderer, font, value, x, y, color, scale);
  };
  if (screen_ == Screen::Title) {
    print(body, locale_.get(source_text("Locked")), box.x + 16, box.y + 13, pixel_ui::amber, 2);
    const auto campaign = layout_ == MansionLayout::Courtyard ? source_text("The Courtyard House") : source_text("Mari’s kitchen and Hoshi’s storeroom");
    text_.draw(renderer, small, text_.layout(small, locale_.get(campaign), box.w - 34),
               box.x + 17, box.y + 39, 12, pixel_ui::mutedPaper);
    ui::fill(renderer, {box.x + 15, box.y + 68, box.w - 30, 1}, pixel_ui::mutedBrass);
  } else {
    std::string_view heading;
    switch (screen_) {
      case Screen::Pause: heading = source_text("Paused"); break;
      case Screen::Settings: heading = source_text("Settings"); break;
      case Screen::Load: heading = source_text("Load game"); break;
      case Screen::NewGame: heading = source_text("New game"); break;
      case Screen::Confirm: heading = source_text("Overwrite the save?"); break;
      default: break;
    }
    print(body, locale_.get(heading), box.x + 14, box.y + 12, pixel_ui::amber);
    if (screen_ == Screen::Confirm) {
      const auto detail = locale_.format(source_text("Progress in slot {0} will be replaced."), {std::to_string(replaceSlot_ + 1)});
      text_.draw(renderer, body, text_.layout(body, detail, box.w - 28), box.x + 14, box.y + 34, 15, pixel_ui::paper);
    }
  }

  const auto& frame = app_.frame();
  const auto options = rows();
  for (std::size_t i = 0; i < options.size(); ++i) {
    const auto& option = options[i];
    const auto row = row_box(i);
    const bool active = option.enabled && selected_ == i;
    if (active) {
      ui::fill(renderer, row, {56, 42, 37});
      ui::fill(renderer, {row.x, row.y, 2, row.h}, pixel_ui::brass);
    } else if (option.enabled && row.contains(frame.mouseX, frame.mouseY)) {
      ui::fill(renderer, row, {43, 35, 38});
    }
    const Color color = !option.enabled ? pixel_ui::mutedPaper : active ? pixel_ui::amber : pixel_ui::paper;
    print(body, option.label, row.x + 7, row.y + 4, color);
    if (!option.value.empty()) {
      const bool adjust = screen_ == Screen::Settings;
      const float valueX = row.x + row.w - (adjust ? 19 : 6) - text_.measure(small, option.value);
      print(small, option.value, valueX, row.y + 5, pixel_ui::mutedPaper);
      if (adjust) {
        print(small, "‹", valueX - 10, row.y + 5, color);
        print(small, "›", row.x + row.w - 10, row.y + 5, color);
      }
    }
  }

  const auto footer = box.y + box.h - 18;
  if (screen_ != Screen::Title)
    pixel_ui::keycap(renderer, text_, {box.x + 12, footer, 25, 13}, "Esc");
  const auto arrows = screen_ == Screen::Settings ? "↑ ↓  ← →" : "↑ ↓";
  const float hintWidth = text_.measure(small, arrows) + 10;
  pixel_ui::keycap(renderer, text_, {std::floor(box.x + (box.w - hintWidth) / 2), footer, hintWidth, 13}, arrows);
  pixel_ui::keycap(renderer, text_, {box.x + box.w - 48, footer, 36, 13}, "Enter");

  if (!notice_.empty()) {
    const float maxWidth = screen_ == Screen::Title ? width_ - 250.f : width_ - 40.f;
    const auto lines = text_.layout(small, locale_.get(notice_), maxWidth - 20);
    const float width = lines.width + 20;
    const float height = 10 + 13.f * lines.lines.size();
    const float left = screen_ == Screen::Title ? 232 : std::floor((width_ - width) / 2);
    const Rect status{left, height_ - height - 8, width, height};
    pixel_ui::panel(renderer, status);
    text_.draw(renderer, small, lines, status.x + 10, status.y + 4, 13, pixel_ui::amber);
  }
}

}  // namespace vz
