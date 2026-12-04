#pragma once

#include <string>
#include <utility>
#include <vector>

namespace vz {

struct DialogueLine {
  std::string text, portrait, speaker, pose;
};

struct NovelPosition {
  std::string scene;
  std::size_t line = 0;
};

using DialogueChoices = std::vector<std::pair<std::string, std::string>>;

}  // namespace vz
