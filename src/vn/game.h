#pragma once

#include <SDL3/SDL.h>

#include <map>
#include <string>
#include <vector>

#include "engine/app.h"
#include "engine/assets.h"
#include "engine/audio.h"
#include "engine/text.h"
#include "vn/script.h"
#include "vn/stage.h"
#include "vn/vm.h"

namespace vz {

class Game {
 public:
  Game(App& app, Assets& assets, TextRenderer& text, Audio& audio);

  bool init();
  void update(float dt);
  void draw();

  // Used by the CLI (screenshots, replay, script checks).
  void start_new_game();
  void advance_debug(int lines);
  void force_choice(int option);
  bool auto_step();
  bool advance_to_choice();
  bool finished() const { return vm_.done(); }
  bool quit_requested() const { return quitRequested_; }
  const Program& program() const { return program_; }
  void set_language(const std::string& lang);
  void on_quit();
  void show_screen_for_capture(const std::string& name);

 private:
  enum class Screen { Menu, Playing, Pause, Settings, Achievements, Finale };

  struct Item {
    std::string id;
    std::string label;
    Rect rect;
    bool enabled = true;
  };

  struct Settings {
    float music = 0.75f;
    float sfx = 0.9f;
    float cps = 45.0f;
    std::string lang = "ru";
    bool fullscreen = false;
  };

  struct SaveData {
    bool valid = false;
    std::string lang;
    VmSnapshot snapshot;
    std::string bg, pose, expr, music;
  };

  void load_settings();
  void save_settings();
  void apply_settings();
  void load_script();
  bool read_save();
  void write_save();

  void activate(const std::string& id);
  void handle_common_key(App::Key key);
  void draw_menu();
  void draw_settings();
  void draw_achievements();
  void draw_dialogue();
  void draw_pause();
  void draw_finale();
  void draw_item(Item& item, bool focused);

  Rect choice_rect(int index) const;
  std::string speaker_name(const std::string& raw) const;
  Color speaker_color(const std::string& raw) const;
  const char* tr(const char* ru, const char* en) const { return settings_.lang == "ru" ? ru : en; }
  void toast(const std::string& message);

  App& app_;
  Assets& assets_;
  TextRenderer& text_;
  Audio& audio_;
  Stage stage_;
  Vm vm_;
  Program program_;
  Settings settings_;
  Screen screen_ = Screen::Menu;
  Screen settingsReturn_ = Screen::Menu;
  std::vector<Item> items_;
  int focus_ = 0;
  std::string pending_;
  std::string prefsDir_;
  SaveData save_;
  std::vector<int> endings_;
  std::vector<std::string> achievements_;
  std::vector<std::string> allAchievements_;
  float time_ = 0.0f;
  float toastTime_ = 0.0f;
  std::string toastText_;
  std::string scriptStatus_;
  bool quitRequested_ = false;
};

}  // namespace vz
