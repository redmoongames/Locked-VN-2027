#pragma once

#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "Exploration/exploration.h"

namespace vz {

enum class SaveStatus;

// Owns the exploration session and the screens that can suspend or replace it.
class GameMenu {
 public:
  GameMenu(App&, Assets&, TextRenderer&, Audio&, Localization&, MansionLayout,
           std::string_view windowTitle, int width, int height, bool hoshiFullBody);
  ~GameMenu();

  bool start_direct(const std::string& spawn);
  bool start_sprite_room();
  void update(float dt);
  void draw();
  App::Canvas canvas() const;
  std::string scene_description() const;
  bool reload_map();
  std::optional<bool> toggle_darkness();
  void pause_for_console(bool paused);
  bool quit() const { return quit_; }

 private:
  enum class Screen { Title, Playing, Pause, Load, NewGame, Confirm, Settings };
  enum class Action { Continue, NewGame, Load, Settings, Title, Exit, Slot, Replace, Back,
                      Language, Fullscreen, Volume, SpriteRoom, Artbook };

  struct Row {
    Action action;
    std::string label;
    std::string value;
    bool enabled = true;
    int slot = -1;
  };
  struct Slot {
    std::filesystem::path path;
    std::filesystem::file_time_type modified = std::filesystem::file_time_type::min();
    SaveStatus status{};
    int memory = 0;
    int stars = 0;
  };

  std::unique_ptr<Exploration> make_game();
  void refresh_slots();
  void show(Screen screen, int focusSlot = -1);
  void back();
  void resume();
  void launch(int slot, bool newGame);
  void activate(const Row&, int direction);
  void load_settings();
  void save_settings();
  std::vector<Row> rows() const;
  Rect panel() const;
  Rect row_box(std::size_t index) const;
  void draw_backdrop();
  void update_novel();
  void return_to_title();

  App& app_;
  Assets& assets_;
  TextRenderer& text_;
  Audio& audio_;
  Localization& locale_;
  MansionLayout layout_;
  std::string_view windowTitle_;
  int width_, height_;
  bool hoshiFullBody_;
  std::array<Slot, 3> slots_;
  std::unique_ptr<Exploration> game_;
  std::optional<NovelScene> novel_;
  SDL_Texture* backdrop_ = nullptr;
  bool backdropAttempted_ = false, quit_ = false;
  Screen screen_ = Screen::Title;
  std::size_t selected_ = 0;
  int latest_ = -1, replaceSlot_ = -1;
  std::string settingsPath_;
  std::string_view notice_;
};

}  // namespace vz
