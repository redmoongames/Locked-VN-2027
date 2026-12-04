#include "Engine/debug_console.h"

#include <algorithm>

#include "Engine/localization.h"
#include "Engine/session_log.h"
#include "Engine/text.h"
#include "Engine/ui.h"

namespace vz {
namespace {

constexpr Rect panel{40, 36, 1840, 750};
constexpr Rect logTab{68, 96, 142, 50};
constexpr Rect commandsTab{222, 96, 204, 50};
constexpr SDL_Rect body{68, 168, 1784, 540};
constexpr int rowHeight = 32;
constexpr std::size_t visibleRows = body.h / rowHeight;
constexpr Color foreground{224, 232, 243, 255};
constexpr Color muted{160, 176, 195, 255};
constexpr Color accent{126, 222, 202, 255};

std::size_t previous_character(std::string_view value, std::size_t cursor) {
  while (cursor > 0) {
    --cursor;
    if ((static_cast<unsigned char>(value[cursor]) & 0xC0) != 0x80) break;
  }
  return cursor;
}

void scroll(std::size_t& offset, int rows) {
  if (rows > 0) offset += std::size_t(rows);
  else offset -= std::min(offset, std::size_t(-rows));
}

}  // namespace

DebugConsole::DebugConsole(App& app, TextRenderer& text, const Localization& locale, const SessionLog& log)
    : app_(app), text_(text), locale_(locale), log_(log) {
  add_command("help", "List available commands", [this] {
    std::string result;
    for (const auto& command : commands_) {
      if (!result.empty()) result += '\n';
      result += command.name + "  ·  " + command.description;
    }
    return result;
  });
}

void DebugConsole::add_command(std::string name, std::string description, std::function<std::string()> run) {
  commands_.push_back({std::move(name), std::move(description), std::move(run)});
}

void DebugConsole::set_open(bool open) {
  toggled_ = true;
  open_ = open;
  select_commands(commandsTab_);
}

void DebugConsole::select_commands(bool active) {
  commandsTab_ = active;
  composition_.clear();
  wheelRows_ = 0;
  if (open_ && active) {
    SDL_StartTextInput(app_.window());
    update_text_area();
  } else {
    SDL_StopTextInput(app_.window());
  }
}

void DebugConsole::update_text_area() {
  constexpr SDL_Rect prompt{112, 727, 1730, 42};
  // SDL's text input area uses window points. The overlay has its own coordinates.
  const auto origin = app_.map_mouse(0, 0, App::Canvas::HighDefinition);
  const auto unit = app_.map_mouse(1, 1, App::Canvas::HighDefinition);
  const float sx = 1.f / (unit.x - origin.x), sy = 1.f / (unit.y - origin.y);
  const SDL_Rect windowPrompt{int((prompt.x - origin.x) * sx), int((prompt.y - origin.y) * sy),
                              int(prompt.w * sx), int(prompt.h * sy)};
  SDL_SetTextInputArea(app_.window(), &windowPrompt, 0);
}

void DebugConsole::insert(std::string_view value) {
  // The prompt accepts one line. Keep each insertion on a UTF-8 boundary.
  const auto end = value.find_first_of("\r\n\t");
  value = value.substr(0, end);
  constexpr std::size_t maxBytes = 1024;
  if (value.size() > maxBytes - input_.size()) return;
  input_.insert(cursor_, value);
  cursor_ += value.size();
}

void DebugConsole::submit() {
  const std::string line(utf8_trim(input_));
  if (line.empty()) return;
  if (history_.empty() || history_.back() != line) history_.push_back(line);
  historyIndex_ = history_.size();
  input_.clear();
  draft_.clear();
  cursor_ = 0;
  output_.push_back("> " + line);
  const auto found = std::find_if(commands_.begin(), commands_.end(), [&](const Command& command) {
    return command.name == line;
  });
  const auto result = found == commands_.end() ? "Unknown command. Type help." : found->run();
  std::string_view remaining(result);
  while (!remaining.empty()) {
    const auto end = remaining.find('\n');
    output_.emplace_back(remaining.substr(0, end));
    if (end == std::string_view::npos) break;
    remaining.remove_prefix(end + 1);
  }
  outputOffset_ = 0;
}

void DebugConsole::navigate_history(int direction) {
  if (direction < 0 && historyIndex_ > 0) {
    if (historyIndex_ == history_.size()) draft_ = input_;
    --historyIndex_;
  } else if (direction > 0 && historyIndex_ < history_.size()) {
    ++historyIndex_;
  } else {
    return;
  }
  input_ = historyIndex_ == history_.size() ? draft_ : history_[historyIndex_];
  cursor_ = input_.size();
}

bool DebugConsole::handle(const SDL_Event& event) {
  if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_GRAVE) {
    if (!event.key.repeat) set_open(!open_);
    return true;
  }
  if (!open_) return toggled_ && event.type == SDL_EVENT_TEXT_INPUT;
  switch (event.type) {
    case SDL_EVENT_MOUSE_BUTTON_DOWN: {
      const auto at = app_.map_mouse(event.button.x, event.button.y, App::Canvas::HighDefinition);
      if (event.button.button == SDL_BUTTON_LEFT) {
        if (logTab.contains(at.x, at.y)) select_commands(false);
        if (commandsTab.contains(at.x, at.y)) select_commands(true);
      }
      return true;
    }
    case SDL_EVENT_MOUSE_WHEEL: {
      wheelRows_ += event.wheel.y * 3;
      const auto rows = int(wheelRows_);
      scroll(commandsTab_ ? outputOffset_ : logOffset_, rows);
      wheelRows_ -= rows;
      if (!commandsTab_) horizontalOffset_ = std::max(0.f, horizontalOffset_ + event.wheel.x * 64.f);
      return true;
    }
    case SDL_EVENT_TEXT_INPUT: {
      const std::string_view input(event.text.text);
      const bool toggleText = toggled_ && (input == "`" || input == "~" || input == "ё" || input == "Ё");
      if (commandsTab_ && !toggleText) {
        insert(input);
        composition_.clear();
      }
      return true;
    }
    case SDL_EVENT_TEXT_EDITING:
      if (commandsTab_) composition_ = event.edit.text;
      return true;
    case SDL_EVENT_KEY_DOWN:
      break;
    case SDL_EVENT_KEY_UP:
      return true;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
      if (commandsTab_) update_text_area();
      return false;
    default:
      return false;
  }

  const auto key = event.key.key;
  if (key == SDLK_ESCAPE && !event.key.repeat) set_open(false);
  if (key == SDLK_TAB && !event.key.repeat) select_commands(!commandsTab_);
  if (key == SDLK_PAGEUP || key == SDLK_PAGEDOWN)
    scroll(commandsTab_ ? outputOffset_ : logOffset_, key == SDLK_PAGEUP ? int(visibleRows) : -int(visibleRows));
  if (!commandsTab_) {
    if (key == SDLK_UP || key == SDLK_DOWN) scroll(logOffset_, key == SDLK_UP ? 1 : -1);
    if (key == SDLK_LEFT || key == SDLK_RIGHT)
      horizontalOffset_ = std::max(0.f, horizontalOffset_ + (key == SDLK_RIGHT ? 96.f : -96.f));
    if (key == SDLK_END) { logOffset_ = 0; horizontalOffset_ = 0; }
    return true;
  }

  if (key == SDLK_UP || key == SDLK_DOWN) navigate_history(key == SDLK_UP ? -1 : 1);
  if (key == SDLK_HOME) cursor_ = 0;
  if (key == SDLK_END) cursor_ = input_.size();
  if (!composition_.empty()) return true;
  if (key == SDLK_LEFT) cursor_ = previous_character(input_, cursor_);
  if (key == SDLK_RIGHT) cursor_ += utf8_offset(std::string_view(input_).substr(cursor_), 1);
  if (key == SDLK_BACKSPACE) {
    const auto start = previous_character(input_, cursor_);
    input_.erase(start, cursor_ - start);
    cursor_ = start;
  }
  if (key == SDLK_DELETE) input_.erase(cursor_, utf8_offset(std::string_view(input_).substr(cursor_), 1));
  if ((key == SDLK_RETURN || key == SDLK_KP_ENTER) && !event.key.repeat) submit();
  if (key == SDLK_V && (event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) && SDL_HasClipboardText()) {
    auto* paste = SDL_GetClipboardText();
    if (paste) insert(paste);
    SDL_free(paste);
  }
  return true;
}

void DebugConsole::draw() {
  auto* renderer = app_.renderer();
  auto* font = text_.console();
  const auto line = [&](std::string_view value, float x, float y, Color color) {
    text_.draw_line(renderer, font, value, x, y, color);
  };
  ui::fill(renderer, panel, {12, 19, 30, 238});
  ui::fill(renderer, {panel.x, panel.y, panel.w, 2}, accent);
  line(locale_.get(source_text("Developer console")), 68, 50, foreground);
  const auto close = locale_.get(source_text("~  ·  Esc to close"));
  line(close, 1852 - text_.measure(font, close), 50, muted);
  ui::fill(renderer, commandsTab_ ? commandsTab : logTab, {33, 54, 68, 255});
  line(locale_.get(source_text("Log")), 85, 104, commandsTab_ ? muted : accent);
  line(locale_.get(source_text("Commands")), 239, 104, commandsTab_ ? accent : muted);
  ui::fill(renderer, {68, 155, 1784, 1}, {66, 82, 102, 255});
  SDL_SetRenderClipRect(renderer, &body);
  float y = body.y;
  if (commandsTab_) {
    outputOffset_ = std::min(outputOffset_, output_.size() - std::min(output_.size(), visibleRows));
    const auto end = output_.size() - outputOffset_;
    const auto start = end - std::min(end, visibleRows);
    if (output_.empty()) line(locale_.get(source_text("Type help to list commands.")), body.x, y, muted);
    for (std::size_t i = start; i < end; ++i, y += rowHeight) line(output_[i], body.x, y, foreground);
  } else {
    for (const auto& entry : log_.page(visibleRows, logOffset_)) {
      line(entry.text, body.x - horizontalOffset_, y, entry.priority >= SDL_LOG_PRIORITY_WARN ?
           Color{255, 190, 132, 255} : foreground);
      y += rowHeight;
    }
  }
  SDL_SetRenderClipRect(renderer, nullptr);
  if (commandsTab_) {
    constexpr SDL_Rect prompt{68, 727, 1784, 42};
    ui::fill(renderer, {68, 727, 1784, 42}, {29, 42, 59, 255});
    SDL_SetRenderClipRect(renderer, &prompt);
    const float cursorX = text_.measure(font, std::string_view(input_).substr(0, cursor_));
    const float offset = std::max(0.f, cursorX - (body.w - 88.f));
    line(">", 82, 731, accent);
    constexpr SDL_Rect inputClip{112, 727, 1730, 42};
    SDL_SetRenderClipRect(renderer, &inputClip);
    const float x = 112.f - offset;
    std::string edited = input_;
    edited.insert(cursor_, composition_);
    line(edited, x, 731, foreground);
    ui::fill(renderer, {x + cursorX, 734, 2, 28}, accent);
    SDL_SetRenderClipRect(renderer, nullptr);
  } else {
    constexpr SDL_Rect footer{68, 727, 1784, 42};
    SDL_SetRenderClipRect(renderer, &footer);
    const std::string_view path = log_.path();
    line(path.empty() ? locale_.get(source_text("Session log")) : path, 68, 731, muted);
    SDL_SetRenderClipRect(renderer, nullptr);
  }
}

}  // namespace vz
