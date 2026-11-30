#include <SDL3/SDL.h>

#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

#include "engine/app.h"
#include "engine/assets.h"
#include "engine/audio.h"
#include "engine/core.h"
#include "engine/text.h"
#include "vn/asset_aliases.h"
#include "vn/game.h"

namespace fs = std::filesystem;

namespace {

void usage() {
  std::printf(
      "Locked-VN-2027 — Взаперти (C++ port)\n"
      "Usage: locked [options]\n"
      "  --assets DIR   assets directory\n"
      "  --lang ru|en   interface / script language\n"
      "  --shot FILE    render a frame to PNG and exit\n"
      "  --skip N       advance N dialogue steps before the screenshot\n"
      "  --choice N     pick option N at the first choice\n"
      "  --replay       headless playthrough, always picking the first option\n"
      "  --check        parse the script and print diagnostics\n"
      "  --version      print version\n");
}

}  // namespace

int main(int argc, char** argv) {
  std::string assetsDir;
  std::string lang;
  std::string shot;
  std::string checkScript;
  std::string probe;
  std::string screen;
  int skip = 0;
  int choice = -1;
  bool replay = false;
  bool check = false;
  bool untilChoice = false;
  int frames = 0;

  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    auto next = [&](const char* name) -> std::string {
      if (i + 1 >= argc) {
        std::fprintf(stderr, "%s requires a value\n", name);
        std::exit(2);
      }
      return argv[++i];
    };
    if (arg == "--assets") assetsDir = next("--assets");
    else if (arg == "--lang") lang = next("--lang");
    else if (arg == "--shot") shot = next("--shot");
    else if (arg == "--skip") skip = std::atoi(next("--skip").c_str());
    else if (arg == "--choice") choice = std::atoi(next("--choice").c_str());
    else if (arg == "--probe") probe = next("--probe");
    else if (arg == "--screen") screen = next("--screen");
    else if (arg == "--until-choice") untilChoice = true;
    else if (arg == "--frames") frames = std::atoi(next("--frames").c_str());
    else if (arg == "--replay") replay = true;
    else if (arg == "--check") check = true;
    else if (arg == "--version") { std::printf("Locked-VN-2027 %s\n", VZ_VERSION); return 0; }
    else if (arg == "--help" || arg == "-h") { usage(); return 0; }
    else {
      std::fprintf(stderr, "unknown option: %s\n", arg.c_str());
      usage();
      return 2;
    }
  }
  (void)checkScript;

  vz::App app;
  const bool hidden = replay || check || frames > 0;
  if (!app.init("Взаперти / Locked — visual novel", hidden)) return 1;

  vz::Assets assets;
  if (!assets.init(app.renderer(), assetsDir)) {
    std::fprintf(stderr, "assets not found; pass --assets DIR\n");
    return 1;
  }

  vz::TextRenderer text;
  text.init(assets.path("fonts/Montserrat-Regular.ttf"), assets.path("fonts/Montserrat-Black.ttf"));

  vz::Audio audio;
  audio.init(assets);

  if (!probe.empty()) {
    SDL_Texture* tex = assets.texture(probe);
    if (!tex) {
      std::fprintf(stderr, "probe: %s not found\n", probe.c_str());
      return 1;
    }
    float w = 0, h = 0;
    SDL_GetTextureSize(tex, &w, &h);
    app.begin_frame();
    const SDL_FRect dst{0, 0, w, h};
    SDL_RenderTexture(app.renderer(), tex, nullptr, &dst);
    app.end_frame();
    const bool ok = app.screenshot(shot.empty() ? "probe.png" : shot);
    std::printf("probe %s %.0fx%.0f -> %s\n", probe.c_str(), w, h, ok ? "ok" : "failed");
    return ok ? 0 : 1;
  }

  vz::Game game(app, assets, text, audio);
  game.init();
  if (!lang.empty()) game.set_language(lang);

  if (check) {
    std::printf("%s\n", game.program().stats().c_str());
    std::vector<vz::Diagnostic> issues;
    const int missing = game.program().check_assets(
        [&](const vz::Instruction& ins, std::string& why) {
          auto exists = [&](const std::string& rel) {
            return fs::exists(assets.path(rel));
          };
          switch (ins.op) {
            case vz::Op::Bg:
              if (!exists("art/bg/" + ins.a + ".png") && !exists("art/bg/" + ins.a + ".jpg")) {
                why = "missing background: " + ins.a;
                return false;
              }
              break;
            case vz::Op::Show:
              if (!exists("art/hoshi/poses/" + ins.b + ".png")) {
                why = "missing pose: " + ins.b;
                return false;
              }
              if (ins.c != "none" && !exists("art/hoshi/expressions/" + ins.c + ".png")) {
                why = "missing expression: " + ins.c;
                return false;
              }
              break;
            case vz::Op::Music: {
              const std::string name = vz::canonical_asset_name(ins.a);
              if (!exists("audio/music/" + name + ".ogg") && !exists("audio/music/" + name + ".mp3") &&
                  !exists("audio/sfx/" + name + ".mp3")) {
                why = "missing music: " + ins.a;
                return false;
              }
              break;
            }
            case vz::Op::Sound: {
              const std::string name = vz::canonical_asset_name(ins.a);
              if (!exists("audio/sfx/" + name + ".ogg") && !exists("audio/sfx/" + name + ".mp3") &&
                  !exists("audio/sfx/" + name + ".wav") && !exists("audio/music/" + name + ".mp3")) {
                why = "missing sound: " + ins.a;
                return false;
              }
              break;
            }
            default:
              break;
          }
          return true;
        },
        &issues);
    for (const auto& d : issues) {
      std::printf("%s:%d: warning: %s\n", game.program().source_name.c_str(), d.line,
                  d.message.c_str());
    }
    for (const auto& d : game.program().diagnostics) {
      std::printf("%s:%d: %s %s\n", game.program().source_name.c_str(), d.line,
                  d.error ? "error:" : "warning:", d.message.c_str());
    }
    std::printf("missing asset references: %d\n", missing);
    return game.program().errors() > 0 ? 1 : 0;
  }

  if (replay) {
    game.start_new_game();
    int steps = 0;
    while (!game.finished() && steps < 200000) {
      if (!game.auto_step()) break;
      ++steps;
    }
    std::printf("replay finished in %d steps, done=%d\n", steps, game.finished() ? 1 : 0);
    return game.finished() ? 0 : 1;
  }

  if (!shot.empty()) {
    if (!screen.empty() && screen != "game") {
      game.show_screen_for_capture(screen);
    } else {
      game.start_new_game();
      if (untilChoice) {
        game.advance_to_choice();
      } else {
        game.advance_debug(skip);
      }
    }
    if (choice >= 0) game.force_choice(choice);
    for (int i = 0; i < 40; ++i) {
      game.update(1.0f / 30.0f);
      app.begin_frame();
      game.draw();
      app.end_frame();
    }
    const bool ok = app.screenshot(shot);
    std::printf(ok ? "screenshot written: %s\n" : "screenshot failed: %s\n", shot.c_str());
    return ok ? 0 : 1;
  }

  if (frames > 0) {
    for (int i = 0; i < frames; ++i) {
      app.pump();
      game.update(1.0f / 60.0f);
      app.begin_frame();
      game.draw();
      app.end_frame();
    }
    std::printf("ran %d frames\n", frames);
    return 0;
  }

  Uint64 last = SDL_GetTicks();
  while (!app.frame().quit) {
    app.pump();
    const Uint64 now = SDL_GetTicks();
    const float dt = std::min(0.05f, static_cast<float>(now - last) / 1000.0f);
    last = now;
    game.update(dt);
    app.begin_frame();
    game.draw();
    app.end_frame();
    if (game.quit_requested()) break;
  }
  game.on_quit();
  return 0;
}
