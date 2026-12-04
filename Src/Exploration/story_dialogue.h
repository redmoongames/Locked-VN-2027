#pragma once

#include <functional>
#include <string_view>

#include "Exploration/dialogue.h"
#include "json.hpp"

namespace vz {

using StoryFlag = std::function<bool(std::string_view)>;

std::vector<DialogueLine> story_lines(const nlohmann::json& node, const StoryFlag& has_flag);
DialogueChoices story_choices(const nlohmann::json& node, const StoryFlag& has_flag);

}  // namespace vz
