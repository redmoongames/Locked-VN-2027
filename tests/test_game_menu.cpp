#include <SDL3/SDL.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>

#include "engine/audio.h"
#include "engine/localization.h"
#include "engine/location_paths.h"
#include "exploration/game_menu.h"
#include "exploration/hoshi_repairs.h"

namespace {

using namespace vz;
constexpr auto layout = MansionLayout::Courtyard;
constexpr char title[] = "Locked — The Courtyard House";
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

bool check(bool condition, const char* message) {
  if (!condition) std::fprintf(stderr, "%s\n", message);
  return condition;
}

Surface capture(App& app) {
  Surface screen(SDL_RenderReadPixels(app.renderer(), nullptr), SDL_DestroySurface);
  return Surface(screen ? SDL_ConvertSurface(screen.get(), SDL_PIXELFORMAT_RGBA32) : nullptr, SDL_DestroySurface);
}

bool same_scene(const Surface& first, const Surface& second, int skipRows = 70) {
  if (!first || !second || first->w != second->w || first->h != second->h) return false;
  const auto* a = static_cast<const char*>(first->pixels);
  const auto* b = static_cast<const char*>(second->pixels);
  for (int y = skipRows; y < first->h; ++y) {
    if (std::memcmp(a + y * first->pitch, b + y * second->pitch, std::size_t(first->w) * 4)) return false;
  }
  return true;
}

}  // namespace

int main(int argc, char** argv) {
  using namespace vz;
  if (argc != 2 || !SDL_CreateDirectory(argv[1])) return 1;
  const auto directory = location_paths::from_utf8(argv[1]);
  const auto settings = location_paths::utf8(directory / "settings.json");
  const auto campaign = location_paths::utf8(directory / "courtyard.json");
  SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "VZ_COURTYARD_REPAIR_SAVE", campaign.c_str(), true);
  SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "VZ_SETTINGS_SAVE", settings.c_str(), true);
  App app;
  if (!app.init(title, 480, 270, true)) return 1;
  Assets assets;
  TextRenderer text;
  if (!assets.init(app.renderer()) || !text.init(assets)) return 1;
  Audio audio;
  Localization locale(assets, "ru");

  const auto first = Exploration::save_path(layout);
  const auto second = Exploration::save_path(layout, 1);
  const auto third = Exploration::save_path(layout, 2);
  const auto legacy = directory / "legacy.json";
  auto legacyRoutes = legacy;
  legacyRoutes += ".routes.json";
  constexpr std::string_view oldProgress = R"({"version":1,"power":2,"medium":1})";
  std::filesystem::remove(legacy);
  std::filesystem::remove(second);
  SDL_RemovePath(settings.c_str());
  HoshiRepairs save;
  if (!SDL_SaveFile(location_paths::utf8(third).c_str(), "{", 1) ||
      !SDL_SaveFile(location_paths::utf8(legacyRoutes).c_str(), oldProgress.data(), oldProgress.size())) return 1;
  if (!check(save.load(legacy, true, false) == SaveStatus::Ready && save.memory_orbs() == 2 &&
             save.inventory().item(0) == InventoryItem::Lamp &&
             save.inventory().item(1) == InventoryItem::Flashlight &&
             !std::filesystem::exists(legacy) &&
             save.load(legacy, true) == SaveStatus::Ready && std::filesystem::exists(legacy),
             "Legacy saves must be readable from the menu and migrate only when opened")) return 1;
  save.open_empty(first, true);
  save.set_memory_orbs(7);
  auto progress = save.courtyard_progress();
  progress.power = MansionPower::BothPanels;
  if (!save.commit_courtyard(progress)) return 1;
  std::filesystem::last_write_time(first, std::filesystem::file_time_type::clock::now() - std::chrono::hours(1));

  Exploration checkpoint(app, assets, text, audio, locale, title, 480, 270);
  if (!checkpoint.init("dining", layout)) return 1;
  app.begin_frame();
  checkpoint.draw();
  const auto dining = capture(app);

  GameMenu menu(app, assets, text, audio, locale, layout, title, 480, 270, false);
  const auto key = [&](App::Key code) {
    app.frame() = {};
    app.frame().key = code;
    menu.update(0.f);
  };
  const auto click = [&](float x, float y) {
    app.frame() = {};
    app.frame().click = true;
    app.frame().mouseX = x;
    app.frame().mouseY = y;
    menu.update(0.f);
  };
  const auto draw = [&] {
    app.begin_frame();
    menu.draw();
    return capture(app);
  };

  key(App::Key::Enter);
  if (!check(same_scene(dining, draw()), "Continue did not load the dining checkpoint")) return 1;

  key(App::Key::Escape);
  const auto paused = draw();
  app.frame() = {};
  menu.update(6.f);
  if (!check(!same_scene(dining, paused) && same_scene(paused, draw(), 0), "Escape did not pause the game")) return 1;

  click(224, 135);  // Settings in the pause menu.
  key(App::Key::Down);
  key(App::Key::Down);
  key(App::Key::Left);
  if (!check(std::abs(audio.sfx_volume() - .8f) < .001f, "Settings did not change sound volume")) return 1;
  key(App::Key::Escape);
  key(App::Key::Escape);
  if (!check(same_scene(dining, draw()), "Closing settings did not return to the paused game")) return 1;

  key(App::Key::Escape);
  click(224, 155);  // Main menu.
  click(98, 134);   // New game.
  key(App::Key::Enter);
  const auto opening = draw();
  if (!check(save.load(second, true) == SaveStatus::Ready && save.memory_orbs() == 0 &&
             save.load(first, true) == SaveStatus::Ready && save.memory_orbs() == 7 &&
             save.load(third, true) == SaveStatus::Unreadable && !same_scene(dining, opening),
             "New game did not use an empty slot")) return 1;

  key(App::Key::Escape);
  click(224, 112);  // Load.
  key(App::Key::Enter);
  if (!check(same_scene(dining, draw()), "Loading slot one did not restore its checkpoint")) return 1;
  key(App::Key::Escape);
  click(224, 155);
  key(App::Key::Enter);
  if (!check(same_scene(opening, draw()), "Continue did not prefer the most recent save")) return 1;

  key(App::Key::Escape);
  click(224, 155);
  click(98, 134);
  click(140, 96);  // Occupied slot one.
  key(App::Key::Enter);  // The confirmation defaults to Cancel.
  if (!check(save.load(first, true) == SaveStatus::Ready && save.memory_orbs() == 7,
             "Cancelled overwrite changed an existing save")) return 1;
  key(App::Key::Enter);
  key(App::Key::Down);
  key(App::Key::Enter);
  if (!check(save.load(first, true) == SaveStatus::Ready && save.memory_orbs() == 0 &&
             save.courtyard_progress().power == MansionPower::Off,
             "Confirmed overwrite did not create clean progress")) return 1;

  const auto ordinaryLight = draw();
  SDL_Event tab{};
  tab.type = SDL_EVENT_KEY_DOWN;
  tab.key.key = SDLK_TAB;
  tab.key.scancode = SDL_SCANCODE_TAB;
  if (!SDL_PushEvent(&tab)) return 1;
  app.pump();
  menu.update(0.f);
  if (!check(!same_scene(ordinaryLight, draw()), "Tab did not open the inventory")) return 1;
  key(App::Key::Enter);
  key(App::Key::Down);
  key(App::Key::Enter);
  if (!check(save.load(first, true) == SaveStatus::Ready &&
             save.inventory().item(Inventory::head) == InventoryItem::None,
             "The head slot accepted the lamp")) return 1;
  key(App::Key::Right);
  key(App::Key::Enter);
  click(202, 114);
  click(158, 180);
  if (!check(save.load(first, true) == SaveStatus::Ready &&
             save.inventory().item(Inventory::head) == InventoryItem::Flashlight &&
             save.inventory().item(Inventory::hand) == InventoryItem::Lamp &&
             save.inventory().item(0) == InventoryItem::None && save.inventory().item(1) == InventoryItem::None,
             "Equipment was not moved out of the pack or persisted")) return 1;

  click(320, 180);
  click(280, 114);
  click(158, 180);
  click(320, 180);
  if (!check(save.load(first, true) == SaveStatus::Ready &&
             save.inventory().item(Inventory::head) == InventoryItem::None &&
             save.inventory().item(Inventory::hand) == InventoryItem::Flashlight &&
             save.inventory().item(2) == InventoryItem::Lamp,
             "Could not remove the lamp and move the flashlight to the hand")) return 1;
  key(App::Key::Escape);
  const auto equipped = draw();
  if (!check(!same_scene(ordinaryLight, equipped), "Equipment did not change the light")) return 1;
  key(App::Key::Tab);
  if (!check(!same_scene(equipped, draw()), "Escape did not close the inventory back to the game")) return 1;
  key(App::Key::Tab);
  if (!check(same_scene(equipped, draw()), "Tab did not close the inventory")) return 1;
  key(App::Key::Escape);
  click(224, 155);
  key(App::Key::Enter);
  if (!check(same_scene(equipped, draw()), "Reloading the campaign did not restore equipment and lighting")) return 1;

  key(App::Key::Escape);
  click(224, 182);  // Quit from pause.
  if (!check(menu.quit(), "Quit did not close the game")) return 1;

  Audio restartedAudio;
  GameMenu restarted(app, assets, text, restartedAudio, locale, layout, title, 480, 270, false);
  return check(std::abs(restartedAudio.sfx_volume() - .8f) < .001f, "Sound settings were not restored") ? 0 : 1;
}
