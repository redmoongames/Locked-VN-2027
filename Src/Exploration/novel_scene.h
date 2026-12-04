#pragma once

#include "Engine/app.h"
#include "Exploration/dialogue.h"

namespace vz {

class Assets;
class TextRenderer;
class Localization;

struct NovelScene {
  NovelPosition position;
  std::string background, next;
  enum class Exit { Mansion, Title } exit = Exit::Title;
  std::vector<DialogueLine> lines;
  DialogueChoices choices;
  std::size_t selected = 0;
  bool saveError = false;

  bool last_line() const { return position.line == lines.size() - 1; }
  bool confirm(const App::Frame& frame);
  void draw(SDL_Renderer*, Assets&, TextRenderer&, const Localization&) const;
};

}  // namespace vz
