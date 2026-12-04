#pragma once

#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "Engine/app.h"

namespace vz {

class SessionLog;
class TextRenderer;
class Localization;

class DebugConsole {
 public:
  DebugConsole(App&, TextRenderer&, const Localization&, const SessionLog&);
  void add_command(std::string name, std::string description, std::function<std::string()> run);
  void begin_input() { toggled_ = false; }
  bool handle(const SDL_Event& event);
  bool open() const { return open_; }
  bool toggled() const { return toggled_; }
  void draw();

 private:
  struct Command {
    std::string name, description;
    std::function<std::string()> run;
  };

  void set_open(bool open);
  void select_commands(bool active);
  void update_text_area();
  void submit();
  void navigate_history(int direction);
  void insert(std::string_view text);

  App& app_;
  TextRenderer& text_;
  const Localization& locale_;
  const SessionLog& log_;
  bool open_ = false, commandsTab_ = false, toggled_ = false;
  std::size_t logOffset_ = 0, outputOffset_ = 0;
  float horizontalOffset_ = 0;
  float wheelRows_ = 0;
  std::vector<Command> commands_;
  std::vector<std::string> output_, history_;
  std::string input_, draft_, composition_;
  std::size_t historyIndex_ = 0, cursor_ = 0;
};

}  // namespace vz
