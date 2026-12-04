#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

#include "Engine/app.h"
#include "Engine/assets.h"
#include "Engine/text.h"
#include "Exploration/novel_scene.h"

namespace vz {

class Audio;
class Localization;
enum class MansionLayout { MariWing, Courtyard };

class Exploration {
 public:
  Exploration(App&, Assets&, TextRenderer&, Audio&, Localization&, std::string_view windowTitle,
              int width, int height, bool hoshiFullBody = false);
  ~Exploration();
  static std::filesystem::path save_path(MansionLayout layout, int slot = 0);
  bool init(const std::string& spawn, MansionLayout layout);
  bool init_sprite_room();
  bool start_campaign(MansionLayout layout, const std::filesystem::path& save, bool newGame, bool withPrologue = false);
  bool init_preview(MansionLayout layout);
  bool self_test_stairs(const std::string& screenshots = {});
  bool self_test_courtyard(const std::string& screenshots = {});
  bool self_test_story();
  bool self_test_mansion_walk(const std::string& screenshots = {});
  bool self_test_mari_wing(const std::string& screenshots = {});
  bool self_test_strike();
  bool self_test_sprite_room(const std::string& screenshots = {});
  void update(float dt);
  void draw(bool showInterface = true);
  bool toggle_darkness();
  bool has_open_panel() const;
  bool campaign_exit_requested() const;
  std::optional<NovelScene> novel_scene(std::optional<NovelPosition> position = {}) const;
  bool save_novel_position(std::optional<NovelPosition> position);
  std::string_view map_name() const;
  bool reload_map();
  void sync_keys();

 private:
  struct Impl;
  std::unique_ptr<Impl> p_;
};

}  // namespace vz
