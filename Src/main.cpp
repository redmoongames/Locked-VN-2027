#include <SDL3/SDL.h>

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>

#include "Engine/app.h"
#include "Engine/assets.h"
#include "Engine/audio.h"
#include "Engine/debug_console.h"
#include "Engine/localization.h"
#include "Engine/preferences.h"
#include "Engine/session_log.h"
#include "Engine/text.h"
#include "Exploration/exploration.h"
#include "Exploration/game_menu.h"

namespace {

constexpr auto title = vz::source_text("Locked — The Courtyard House");
constexpr auto mariWingTitle = vz::source_text("Locked — Mari’s Kitchen and Hoshi’s Storeroom");

enum class Test { None, Repairs, Walkthrough, Strike, Courtyard, Stairs, SpriteRoom, Story };

void usage() {
  std::printf(
      "%s\n"
      "Usage: locked [options]\n"
      "  --courtyard    jump directly into the courtyard mansion\n"
      "  --mari-wing   start the previous mansion map\n"
      "  --courtyard-test  verify routes and upgrades (--shot DIR saves room captures)\n"
      "  --story-test  verify the campaign choices, projects and endings\n"
      "  --stairs-test  verify the central stairs in both directions (--shot DIR saves landings)\n"
      "  --hoshi-room   jump to Hoshi's room in the previous mansion\n"
      "  --hoshi-full-body  use Hoshi's full-body dialogue poses\n"
      "  --sprite-room  open the character and radio preview room\n"
      "  --sprite-room-test  verify the preview room (--shot DIR saves captures)\n"
      "  --spawn NAME   choose a starting point (hall or upper_landing for the atrium)\n"
      "  --lang CODE    choose ru, en, es, de, fr or pt-BR\n"
      "  --assets DIR   use a different assets directory\n"
      "  --shot FILE    capture the first frame and exit\n"
      "  --frames N     run N frames and exit\n"
      "  --version      print the game version\n",
      title);
}

}  // namespace

int main(int argc, char** argv) {
  using vz::MansionLayout;
  std::string assetsDir;
  std::string screenshot;
  std::string spawn;
  int frames = 0;
  std::string language;
  bool hoshiFullBody = false;
  bool hoshiRoom = false;
  bool spriteRoom = false;
  bool showVersion = false;
  std::optional<MansionLayout> requestedLayout;
  Test test = Test::None;

  for (int i = 1; i < argc; ++i) {
    const std::string_view arg = argv[i];
    const auto value = [&]() -> std::string_view {
      if (++i == argc) {
        std::fprintf(stderr, "%s requires a value\n", argv[i - 1]);
        std::exit(2);
      }
      return argv[i];
    };
    if (arg == "--assets") {
      assetsDir = value();
    } else if (arg == "--shot") {
      screenshot = value();
    } else if (arg == "--spawn") {
      spawn = value();
    } else if (arg == "--courtyard") {
      requestedLayout = MansionLayout::Courtyard;
    } else if (arg == "--mari-wing") {
      requestedLayout = MansionLayout::MariWing;
    } else if (arg == "--hoshi-room") {
      hoshiRoom = true;
      spawn = "hoshi_entrance";
    } else if (arg == "--lang") {
      language = value();
      if (vz::Localization::find(language) < 0) {
        std::fprintf(stderr, "Unsupported language: %s\n", language.c_str());
        return 2;
      }
    } else if (arg == "--pixel-ui") {
      // Older launch commands can still pass this flag.
    } else if (arg == "--hoshi-full-body") {
      hoshiFullBody = true;
    } else if (arg == "--sprite-room") {
      spriteRoom = true;
    } else if (arg == "--sprite-room-test") {
      test = Test::SpriteRoom;
    } else if (arg == "--frames") {
      const auto count = value();
      const auto end = count.data() + count.size();
      const auto result = std::from_chars(count.data(), end, frames);
      if (result.ec != std::errc{} || result.ptr != end || frames <= 0) {
        std::fprintf(stderr, "--frames requires a positive integer\n");
        return 2;
      }
    } else if (arg == "--mari-wing-test") {
      test = Test::Repairs;
    } else if (arg == "--mansion-walk-test") {
      test = Test::Walkthrough;
    } else if (arg == "--strike-test") {
      test = Test::Strike;
    } else if (arg == "--courtyard-test") {
      test = Test::Courtyard;
    } else if (arg == "--story-test") {
      test = Test::Story;
    } else if (arg == "--stairs-test") {
      test = Test::Stairs;
    } else if (arg == "--version") {
      showVersion = true;
    } else if (arg == "--help" || arg == "-h") {
      usage();
      return 0;
    } else {
      std::fprintf(stderr, "Unknown option: %s\n", argv[i]);
      usage();
      return 2;
    }
  }

  auto layout = requestedLayout.value_or(hoshiRoom ? MansionLayout::MariWing : MansionLayout::Courtyard);
  if (test != Test::None)
    layout = test == Test::Courtyard || test == Test::Stairs || test == Test::Story ? MansionLayout::Courtyard : MansionLayout::MariWing;
  const bool courtyard = layout == MansionLayout::Courtyard;
  const char* windowTitle = courtyard ? title : mariWingTitle;
  if (showVersion) {
    std::printf("%s %s\n", windowTitle, VZ_VERSION);
    return 0;
  }

  vz::SessionLog log;
  vz::App app;
  const bool hidden = test != Test::None || frames > 0 || !screenshot.empty();
  const bool repairCaptures = test == Test::Repairs && !screenshot.empty();
  const int width = repairCaptures ? 640 : 480;
  const int height = repairCaptures ? 360 : 270;
  if (!app.init(windowTitle, width, height, hidden)) return 1;
  if (!hidden) {
    const auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
    if (!log.open_file(vz::preferences::path("session-" + std::to_string(stamp) + ".log")))
      vz::log_warn("Could not open the session log file");
  }

  vz::Assets assets;
  if (!assets.init(app.renderer(), assetsDir)) return 1;

  vz::TextRenderer text;
  if (!text.init(assets)) return 1;
  vz::Localization locale(assets, test != Test::None && language.empty() ? std::string_view("en") : language);
  SDL_SetWindowTitle(app.window(), locale.get(windowTitle).data());
  vz::Audio audio;
  audio.init(assets);

  const bool directStart = requestedLayout.has_value() || !spawn.empty();
  if (spawn.empty()) spawn = courtyard ? "start" : "mari_wing_entrance";
  if (test != Test::None) {
    vz::Exploration mansion(app, assets, text, audio, locale, windowTitle, width, height, hoshiFullBody);
    if (!(test == Test::SpriteRoom ? mansion.init_sprite_room() : mansion.init(spawn, layout))) return 1;
    switch (test) {
      case Test::Repairs: return mansion.self_test_mari_wing(screenshot) ? 0 : 1;
      case Test::Walkthrough: return mansion.self_test_mansion_walk(screenshot) ? 0 : 1;
      case Test::Strike: return mansion.self_test_strike() ? 0 : 1;
      case Test::Courtyard: return mansion.self_test_courtyard(screenshot) ? 0 : 1;
      case Test::Story: return mansion.self_test_story() ? 0 : 1;
      case Test::Stairs: return mansion.self_test_stairs(screenshot) ? 0 : 1;
      case Test::SpriteRoom: return mansion.self_test_sprite_room(screenshot) ? 0 : 1;
      case Test::None: break;
    }
  }

  vz::GameMenu menu(app, assets, text, audio, locale, layout, windowTitle, width, height, hoshiFullBody);
  if (spriteRoom) {
    if (!menu.start_sprite_room()) return 1;
  } else if (directStart && !menu.start_direct(spawn)) {
    return 1;
  }
  vz::DebugConsole console(app, text, locale, log);
  float fps = 0.f;
  console.add_command("scene", "Show the active scene and canvas size", [&] { return menu.scene_description(); });
  console.add_command("fps", "Show the current frame rate", [&] { return std::to_string(std::lround(fps)) + " FPS"; });
  console.add_command("reload_map", "Reload the current exploration map", [&] {
    return menu.reload_map() ? "Map reloaded." : "Map reload unavailable or failed. Check the Log tab.";
  });
  console.add_command("darkness", "Toggle visual darkness in exploration", [&] {
    const auto enabled = menu.toggle_darkness();
    if (!enabled) return "Darkness can be toggled while exploring.";
    return *enabled ? "Darkness enabled." : "Darkness disabled.";
  });
  Uint64 last = SDL_GetTicks();
  int rendered = 0;
  while (true) {
    console.begin_input();
    app.pump([&](const SDL_Event& event) { return console.handle(event); });
    if (app.frame().quit) break;
    const Uint64 now = SDL_GetTicks();
    const float elapsed = static_cast<float>(now - last) / 1000.f;
    last = now;
    if (elapsed > 0) fps += (1.f / elapsed - fps) * .1f;
    if (console.toggled()) menu.pause_for_console(console.open());
    if (!console.open() && !console.toggled()) menu.update(std::min(0.05f, elapsed));
    if (menu.quit()) break;
    app.begin_frame(menu.canvas());
    menu.draw();
    if (console.open()) {
      app.begin_overlay();
      console.draw();
    }
    app.end_frame();
    if (!screenshot.empty()) return app.screenshot(screenshot) ? 0 : 1;
    if (frames > 0 && ++rendered >= frames) break;
  }
  return 0;
}
