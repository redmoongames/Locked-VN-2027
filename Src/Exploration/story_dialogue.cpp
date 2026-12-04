#include "Exploration/story_dialogue.h"

#include <algorithm>

namespace vz {
namespace {

bool matches(const nlohmann::json& entry, const StoryFlag& has_flag) {
  const auto matching = [&](std::string_view key, bool expected) {
    const auto flags = entry.find(key);
    return flags == entry.end() || std::all_of(flags->begin(), flags->end(), [&](const auto& flag) {
      return has_flag(flag.template get_ref<const std::string&>()) == expected;
    });
  };
  return matching("all", true) && matching("none", false);
}

}  // namespace

std::vector<DialogueLine> story_lines(const nlohmann::json& node, const StoryFlag& has_flag) {
  const auto speaker = node.at("speaker").get<std::string>();
  std::vector<DialogueLine> result;
  for (const auto& line : node.at("lines")) {
    if (line.is_string()) result.push_back({line.get<std::string>(), {}, speaker, {}});
    else if (line.is_array()) result.push_back({line.at(1).get<std::string>(), {}, line.at(0).get<std::string>(), {}});
    else if (matches(line, has_flag))
      result.push_back({line.at("text").get<std::string>(), {}, line.value("speaker", speaker),
                        line.value("pose", std::string())});
  }
  return result;
}

DialogueChoices story_choices(const nlohmann::json& node, const StoryFlag& has_flag) {
  DialogueChoices result;
  const auto options = node.find("options");
  if (options != node.end()) {
    for (const auto& option : *options)
      if (matches(option, has_flag))
        result.emplace_back(option.at("text").get<std::string>(), option.at("next").get<std::string>());
  }
  return result;
}

}  // namespace vz
