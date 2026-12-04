#include <SDL3/SDL.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>

#include "Engine/audio.h"
#include "Engine/debug_console.h"
#include "Engine/localization.h"
#include "Engine/location_paths.h"
#include "Engine/session_log.h"
#include "Exploration/game_menu.h"
#include "Exploration/hoshi_repairs.h"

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
  SessionLog log;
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
    app.begin_frame(menu.canvas());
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
  const auto firstPage = draw();
  if (!check(save.load(second, true) == SaveStatus::Ready && save.memory_orbs() == 0 &&
             save.courtyard_progress().novel && save.courtyard_progress().novel->scene == "prologue" &&
             firstPage && firstPage->w == 1920 && firstPage->h == 1080 &&
             save.load(first, true) == SaveStatus::Ready && save.memory_orbs() == 7 &&
             save.load(third, true) == SaveStatus::Unreadable,
             "New game did not start an HD prologue in an empty slot")) return 1;

  const auto logPath = directory / "console-test.log";
  log_info("A message logged before opening the console");
  if (!log.open_file(location_paths::utf8(logPath))) return 1;
  std::size_t offset = 0;
  const auto logPage = log.page(1, offset);
  if (!check(logPage.size() == 1 && logPage[0].text.find("before opening") != std::string::npos,
             "The log missed a message from startup")) return 1;
  DebugConsole console(app, text, locale, log);
  int executions = 0;
  console.add_command("test", "Count command executions", [&] {
    ++executions;
    return "Executed";
  });
  const auto input = [&](SDL_Event event) {
    console.begin_input();
    if (!SDL_PushEvent(&event)) return false;
    app.pump([&](const SDL_Event& queued) { return console.handle(queued); });
    if (console.toggled()) menu.pause_for_console(console.open());
    if (!console.open() && !console.toggled()) menu.update(0.f);
    return true;
  };
  const auto press = [&](SDL_Scancode scancode, SDL_Keycode code) {
    SDL_Event event{};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.scancode = scancode;
    event.key.key = code;
    return input(event);
  };
  if (!press(SDL_SCANCODE_GRAVE, SDLK_UNKNOWN) || !check(console.open(), "Physical tilde key did not open the console"))
    return 1;
  if (!press(SDL_SCANCODE_TAB, SDLK_TAB)) return 1;
  SDL_Event typed{};
  typed.type = SDL_EVENT_TEXT_INPUT;
  typed.text.text = "test";
  if (!input(typed) || !press(SDL_SCANCODE_RETURN, SDLK_RETURN) || !check(executions == 1,
      "Console did not execute text submitted in the Commands tab")) return 1;
  app.begin_frame(menu.canvas());
  menu.draw();
  app.begin_overlay();
  console.draw();
  const auto overlay = capture(app);
  const auto alpha = [&](int x, int y) {
    const auto* pixels = static_cast<const std::uint8_t*>(overlay->pixels);
    return pixels[y * overlay->pitch + x * 4 + 3];
  };
  if (!check(overlay && overlay->w == 1920 && overlay->h == 1080 && alpha(0, 0) == 0 && alpha(45, 50) > 0,
             "The console did not draw a transparent HD overlay")) return 1;
  app.end_frame();
  if (!press(SDL_SCANCODE_ESCAPE, SDLK_ESCAPE) || !check(!console.open() && same_scene(firstPage, draw(), 0),
      "Console input leaked into the prologue")) return 1;

  key(App::Key::Enter);
  const auto opening = draw();
  if (!check(!same_scene(firstPage, opening, 0) && save.load(second, true) == SaveStatus::Ready &&
             save.courtyard_progress().novel && save.courtyard_progress().novel->line == 1,
             "The next page of the prologue was not saved")) return 1;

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

  key(App::Key::Enter);
  key(App::Key::Enter);
  if (!check(menu.canvas() == App::Canvas::Pixel && save.load(first, true) == SaveStatus::Ready &&
             !save.courtyard_progress().novel, "The prologue did not hand off to the pixel-art mansion")) return 1;

  if (!press(SDL_SCANCODE_GRAVE, SDLK_GRAVE) || !check(console.open(), "Console did not open over the mansion"))
    return 1;
  app.begin_frame(menu.canvas());
  menu.draw();
  app.begin_overlay();
  console.draw();
  app.end_frame();
  if (!press(SDL_SCANCODE_GRAVE, SDLK_GRAVE)) return 1;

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
  if (!check(std::abs(restartedAudio.sfx_volume() - .8f) < .001f, "Sound settings were not restored")) return 1;

  if (save.load(first, true) != SaveStatus::Ready) return 1;
  progress = save.courtyard_progress();
  progress.storyFlags.insert("ending_wake");
  if (!save.commit_courtyard(progress)) return 1;
  GameMenu ending(app, assets, text, audio, locale, layout, title, 480, 270, false);
  app.frame() = {};
  app.frame().key = App::Key::Enter;
  ending.update(0.f);
  if (!check(ending.canvas() == App::Canvas::HighDefinition && ending.scene_description().starts_with("awakening"),
             "A saved awakening did not open the HD epilogue")) return 1;
  ending.update(0.f);
  if (!check(save.load(first, true) == SaveStatus::Ready && save.courtyard_progress().novel &&
             save.courtyard_progress().novel->line == 1, "The epilogue did not save its current page")) return 1;
  ending.update(0.f);
  ending.update(0.f);
  return check(ending.canvas() == App::Canvas::Pixel && ending.scene_description().starts_with("Menu"),
               "The epilogue did not return to the title menu") ? 0 : 1;
}
