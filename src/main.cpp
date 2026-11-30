#include <SDL3/SDL.h>
#if defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#endif

#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

#include "engine/app.h"
#include "exploration/exploration.h"
#include "engine/assets.h"
#include "engine/audio.h"
#include "engine/core.h"
#include "engine/text.h"
#include "vn/asset_aliases.h"
#include "vn/game.h"

namespace fs = std::filesystem;

namespace {

bool bundle_is(const char* identifier) {
#if defined(__APPLE__)
  if (const auto bundle = CFBundleGetMainBundle()) {
    const auto id = CFBundleGetIdentifier(bundle);
    if (!id) return false;
    char name[256]{};
    return CFStringGetCString(id, name, sizeof(name), kCFStringEncodingUTF8) &&
           std::strcmp(name, identifier) == 0;
  }
#else
  (void)identifier;
#endif
  return false;
}

void usage() {
  std::printf(
      "Locked-VN-2027 — Взаперти (C++ port)\n"
      "Usage: locked [options]\n"
      "  --exploration  start the room prototype\n"
      "  --exploration-v2  start the seamless mansion study\n"
      "  --exploration-v3  start the smaller-scale mansion study\n"
      "  --exploration-v4  start the 640x360 mansion study\n"
      "  --compare-320|--compare-480|--compare-640  start the shared four-room study\n"
      "  --compare-640-at-320  show the same 640 scene at 320x180\n"
      "  --compare-640-pixel320  use redesigned 320x180 art on the same map\n"
      "  --compare-640-pixel320-v2  use the second 320x180 art iteration\n"
      "  --compare-640-pixel320-mana  use Mana Seed character templates\n"
      "  --essentials-room  start the 320x180 Essentials bedroom\n"
      "  --compact-mansion  start the compact 320x180 mansion\n"
      "  --compact-mansion-night  compact mansion with moonlit furniture\n"
      "  --varied-mansion  connected mansion with differently sized rooms\n"
      "  --furniture-mansion  compact entry with furniture editing\n"
      "  --mansion-props  explore the new mansion with candidate sprites\n"
      "  --mari-wing  start beside Mari's kitchen in the east wing\n"
      "  --hoshi-kitchen  start in the west kitchen beside Hoshi\n"
      "  --hoshi-room  start at the entrance to Hoshi's sleeping closet\n"
      "  --spawn NAME  choose an exploration spawn\n"
      "  --pixel-ui    preview the pixel interface in exploration mode\n"
      "                Press Space to strike in exploration mode\n"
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
  const bool mariWingBundle = argc == 1 && bundle_is("com.lockedvn.mansion.mari-wing");
  const bool pixelUiBundle = bundle_is("com.lockedvn.mansion.pixel-ui");
  bool exploration = mariWingBundle || bundle_is("com.lockedvn.mansion.props");
  bool hoshiKitchen = exploration;
  bool explorationTest = false;
  bool strikeTest = false;
  bool explorationV2 = false;
  bool explorationV3 = false;
  bool explorationV4 = false;
  int comparisonTier = 0;
  bool compare640At320 = false;
  bool redesigned320 = false;
  bool redesigned320v2 = false;
  bool manaCharacters = false;
  bool essentialsRoom = false;
  bool compactMansion = false;
  bool compactNight = false;
  bool variedMansion = false;
  bool furnitureMansion = false;
  bool mansionProps = exploration;
  bool mansionWalkTest = false;
  bool hoshiRepairTest = false;
  bool mariWing = mariWingBundle;
  bool mariWingTest = false;
  bool dialogueTest = false;
  bool furnitureTest = false;
  bool mariDialogueTest = false;
  bool pixelUi = pixelUiBundle;
  std::string explorationSpawn = mariWingBundle ? "mari_wing_entrance" : "start";

  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    auto next = [&](const char* name) -> std::string {
      if (i + 1 >= argc) {
        std::fprintf(stderr, "%s requires a value\n", name);
        std::exit(2);
      }
      return argv[++i];
    };
    if (arg == "--mari-dialogue-test") { exploration=true;compactMansion=true;compactNight=true;furnitureMansion=true;mariDialogueTest=true; }
    else if (arg == "--furniture-layout-test") { exploration=true;compactMansion=true;compactNight=true;furnitureMansion=true;furnitureTest=true; }
    else if (arg == "--furniture-mansion") { exploration=true;compactMansion=true;compactNight=true;furnitureMansion=true; }
    else if (arg == "--varied-mansion") { exploration=true;compactMansion=true;compactNight=true;variedMansion=true; }
    else if (arg == "--mansion-props") { exploration=true;mansionProps=true;hoshiKitchen=false; }
    else if (arg == "--mari-wing" || arg == "--mari-wing-test") {
      exploration = mansionProps = mariWing = true;
      mariWingTest = arg == "--mari-wing-test";
      explorationSpawn = "mari_wing_entrance";
    }
    else if (arg == "--hoshi-kitchen" || arg == "--hoshi-kitchen-test") {
      exploration = mansionProps = hoshiKitchen = true;
      mansionWalkTest = arg == "--hoshi-kitchen-test";
      explorationSpawn = mansionWalkTest ? "start" : "hoshi_kitchen";
    }
    else if (arg == "--hoshi-room") { exploration=mansionProps=mariWing=true;explorationSpawn="hoshi_entrance"; }
    else if (arg == "--hoshi-repair-test") { exploration=true;mansionProps=true;hoshiRepairTest=true;hoshiKitchen=false; }
    else if (arg == "--mansion-walk-test") { exploration=true;mansionProps=true;mansionWalkTest=true;hoshiKitchen=false; }
    else if (arg == "--hoshi-dialogue-test") { exploration=true;compactMansion=true;compactNight=true;dialogueTest=true; }
    else if (arg == "--compact-mansion-night") { exploration=true;compactMansion=true;compactNight=true; }
    else if (arg == "--compact-mansion") { exploration=true;compactMansion=true; }
    else if (arg == "--essentials-room" || arg == "--essentials-room-test") { exploration=true;essentialsRoom=true;explorationTest=arg.find("-test")!=std::string::npos; }
    else if (arg == "--compare-640-pixel320-mana" || arg == "--compare-640-pixel320-mana-test") { exploration=true;comparisonTier=640;compare640At320=true;redesigned320=true;manaCharacters=true;explorationTest=arg.find("-test")!=std::string::npos; }
    else if (arg == "--compare-640-pixel320-v2" || arg == "--compare-640-pixel320-v2-test") { exploration=true;comparisonTier=640;compare640At320=true;redesigned320=true;redesigned320v2=true;explorationTest=arg.find("-test")!=std::string::npos; }
    else if (arg == "--compare-640-pixel320" || arg == "--compare-640-pixel320-test") { exploration=true;comparisonTier=640;compare640At320=true;redesigned320=true;explorationTest=arg.find("-test")!=std::string::npos; }
    else if (arg == "--compare-640-at-320" || arg == "--compare-640-at-320-test") { exploration=true;comparisonTier=640;compare640At320=true;explorationTest=arg.find("-test")!=std::string::npos; }
    else if (arg == "--compare-320" || arg == "--compare-320-test") { exploration=true;comparisonTier=320;explorationTest=arg.find("-test")!=std::string::npos; }
    else if (arg == "--compare-480" || arg == "--compare-480-test") { exploration=true;comparisonTier=480;explorationTest=arg.find("-test")!=std::string::npos; }
    else if (arg == "--compare-640" || arg == "--compare-640-test") { exploration=true;comparisonTier=640;explorationTest=arg.find("-test")!=std::string::npos; }
    else if (arg == "--exploration-v4-test") { exploration = true; explorationV4 = true; explorationTest = true; }
    else if (arg == "--exploration-v4") { exploration = true; explorationV4 = true; }
    else if (arg == "--exploration-v3-test") { exploration = true; explorationV3 = true; explorationTest = true; }
    else if (arg == "--exploration-v3") { exploration = true; explorationV3 = true; }
    else if (arg == "--exploration-v2-test") { exploration = true; explorationV2 = true; explorationTest = true; }
    else if (arg == "--exploration-v2") { exploration = true; explorationV2 = true; }
    else if (arg == "--strike-test") strikeTest = true;
    else if (arg == "--spawn") explorationSpawn = next("--spawn");
    else if (arg == "--exploration-test") { exploration = true; explorationTest = true; }
    else if (arg == "--exploration") exploration = true;
    else if (arg == "--pixel-ui") pixelUi = true;
    else if (arg == "--assets") assetsDir = next("--assets");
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
  if (strikeTest) exploration = true;
  if (pixelUiBundle && !exploration && !replay && !check && probe.empty()) {
    exploration = mansionProps = true;
  }
  const bool hidden = replay || check || frames > 0 || explorationTest || strikeTest || hoshiRepairTest || mariWingTest;
  const char* title = pixelUiBundle ? "Взаперти — пиксельный особняк" : "Взаперти / Locked — visual novel";
  if (!app.init(title, hidden)) return 1;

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

  if (exploration) {
    int nativeW=(essentialsRoom||compactMansion||mansionProps)?320:comparisonTier?comparisonTier:explorationV4?640:explorationV3?320:480;int nativeH=(essentialsRoom||compactMansion||mansionProps)?180:comparisonTier?comparisonTier*9/16:explorationV4?360:explorationV3?180:270;
    if (mariWingTest && !shot.empty()) { nativeW = 640; nativeH = 360; }
    const int outputDivisor=compare640At320?2:1;
    app.set_pixel_perfect(true, nativeW/outputDivisor, nativeH/outputDivisor);
    vz::Exploration world(app, assets, text, audio, nativeW, nativeH, outputDivisor, redesigned320, pixelUi);
    std::string room=compactMansion?(furnitureMansion?"mansion_furniture_320":variedMansion?"mansion_varied_night_320":compactNight?"mansion_compact_night_320":"mansion_compact_320"):essentialsRoom?"mansion_essentials_bedroom":manaCharacters?"mansion_compare_640_pixel320_mana":redesigned320v2?"mansion_compare_640_pixel320_v2":redesigned320?"mansion_compare_640_pixel320":comparisonTier==640?"mansion_compare_640_art":comparisonTier?"mansion_compare_"+std::to_string(comparisonTier):explorationV4?"mansion_v2_pixel_lands":explorationV3?"mansion_v3_world":explorationV2?"mansion_v2_pixel_lands":"mansion_480_entry";
    if (mansionProps) room = hoshiKitchen ? "mansion_hoshi_kitchen_320" : "mansion_props_320";
    if (mariWing) room = "mansion_mari_320";
    if (!world.init(room, explorationSpawn)) return 1;
    if (mariWingTest) return world.self_test_mari_wing(shot) ? 0 : 1;
    if (hoshiRepairTest) {
      const bool ok = world.self_test_hoshi_repairs(shot);
      std::printf("Hoshi room repair test: %s\n", ok ? "passed" : "failed");
      return ok ? 0 : 1;
    }
    if (mansionWalkTest) return world.self_test_mansion_walk(shot) ? 0 : 1;
    if (strikeTest) {
      const bool ok = world.self_test_strike();
      std::printf("strike self-test: %s\n", ok ? "passed" : "failed");
      return ok ? 0 : 1;
    }
    if (mariDialogueTest) { bool ok=world.self_test_mari_dialogue(); std::printf("mari dialogue self-test: %s\n",ok?"passed":"failed"); return ok?0:1; }
    if (furnitureTest) { bool ok=world.self_test_furniture(); std::printf("furniture self-test: %s\n",ok?"passed":"failed"); return ok?0:1; }
    if (dialogueTest) { bool ok=world.self_test_dialogue(shot); std::printf("dialogue self-test: %s\n",ok?"passed":"failed"); return ok?0:1; }
    if (explorationTest) { bool ok = essentialsRoom ? world.self_test_essentials() : comparisonTier ? world.self_test_comparison() : explorationV4 ? world.self_test_v4() : explorationV3 ? world.self_test_v3() : explorationV2 ? world.self_test_v2() : world.self_test(); std::printf("exploration self-test: %s\n", ok ? "passed" : "failed"); return ok ? 0 : 1; }
    Uint64 last = SDL_GetTicks();
    int n = 0;
    while (!app.frame().quit && !world.quit()) {
      app.pump(); const Uint64 now = SDL_GetTicks();
      float dt = std::min(0.05f, float(now-last)/1000.0f); last=now;
      world.update(dt); app.begin_frame(); world.draw(); app.end_frame();
      if (!shot.empty()) return app.screenshot(shot) ? 0 : 1;
      if (frames > 0 && ++n >= frames) break;
    }
    return 0;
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
