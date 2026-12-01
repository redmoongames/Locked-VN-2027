#include <SDL3/SDL.h>

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>

#include "engine/app.h"
#include "engine/assets.h"
#include "engine/audio.h"
#include "engine/text.h"
#include "exploration/exploration.h"

namespace {

constexpr char title[] = "Взаперти — кухня Мари и чулан Хоши";
constexpr char entrance[] = "mari_wing_entrance";

enum class Test { None, Repairs, Walkthrough, Strike };

void usage() {
  std::printf(
      "%s\n"
      "Usage: locked [options]\n"
      "  --hoshi-room   start at the entrance to Hoshi's closet\n"
      "  --spawn NAME   choose a starting point in the mansion\n"
      "  --pixel-ui     enable the alternate pixel interface\n"
      "  --assets DIR   use a different assets directory\n"
      "  --shot FILE    capture the first frame and exit\n"
      "  --frames N     run N frames and exit\n"
      "  --version      print the game version\n",
      title);
}

}  // namespace

int main(int argc, char** argv) {
  std::string assetsDir;
  std::string screenshot;
  std::string spawn = entrance;
  int frames = 0;
  bool pixelUi = false;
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
    } else if (arg == "--hoshi-room") {
      spawn = "hoshi_entrance";
    } else if (arg == "--pixel-ui") {
      pixelUi = true;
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
    } else if (arg == "--version") {
      std::printf("%s %s\n", title, VZ_VERSION);
      return 0;
    } else if (arg == "--help" || arg == "-h") {
      usage();
      return 0;
    } else {
      std::fprintf(stderr, "Unknown option: %s\n", argv[i]);
      usage();
      return 2;
    }
  }

  vz::App app;
  const bool hidden = test != Test::None || frames > 0 || !screenshot.empty();
  if (!app.init(title, hidden)) return 1;

  vz::Assets assets;
  if (!assets.init(app.renderer(), assetsDir)) return 1;

  vz::TextRenderer text;
  text.init(assets.path("fonts/Montserrat-Regular.ttf"), assets.path("fonts/Montserrat-Black.ttf"));
  vz::Audio audio;
  audio.init(assets);

  const bool repairCaptures = test == Test::Repairs && !screenshot.empty();
  const int width = repairCaptures ? 640 : 320;
  const int height = repairCaptures ? 360 : 180;
  app.set_pixel_perfect(true, width, height);
  vz::Exploration mansion(app, assets, text, audio, width, height, pixelUi);
  if (!mansion.init(spawn)) return 1;

  switch (test) {
    case Test::Repairs: return mansion.self_test_mari_wing(screenshot) ? 0 : 1;
    case Test::Walkthrough: return mansion.self_test_mansion_walk(screenshot) ? 0 : 1;
    case Test::Strike: return mansion.self_test_strike() ? 0 : 1;
    case Test::None: break;
  }

  Uint64 last = SDL_GetTicks();
  int rendered = 0;
  while (!app.frame().quit && !mansion.quit()) {
    app.pump();
    const Uint64 now = SDL_GetTicks();
    const float dt = std::min(0.05f, static_cast<float>(now - last) / 1000.f);
    last = now;
    mansion.update(dt);
    app.begin_frame();
    mansion.draw();
    app.end_frame();
    if (!screenshot.empty()) return app.screenshot(screenshot) ? 0 : 1;
    if (frames > 0 && ++rendered >= frames) break;
  }
  return 0;
}
