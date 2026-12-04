#include "Exploration/courtyard_progress.h"

#include <algorithm>
#include <fstream>
#include <stdexcept>

#include "Engine/core.h"

namespace vz {

void from_json(const nlohmann::json& json, CourtyardProgress& progress) {
  const int power = json.value("power", 0);
  if (power < 0 || power > static_cast<int>(MansionPower::BothPanels))
    throw std::invalid_argument("invalid mansion power stage");
  progress.power = static_cast<MansionPower>(power);
  progress.inspectedFront = json.value("inspected_front", false);
  progress.metHoshi = json.value("met_hoshi", false);
  progress.cabinetMoved = json.value("cabinet_moved", false);
  progress.heardRadio = json.value("heard_radio", false);
  progress.escapedDarkness = json.value("escaped_darkness", false);
  progress.hasMariKey = json.value("has_mari_key", false);
  const int quest = json.value("alpina_quest", 0);
  if (quest < 0 || quest > static_cast<int>(AlpinaQuest::MovedIn))
    throw std::invalid_argument("invalid Alpina quest stage");
  progress.alpinaQuest = static_cast<AlpinaQuest>(quest);
  const auto depth = json.find("deepest_descent");
  if (depth != json.end() && (!depth->is_number_integer() ||
      (!depth->is_number_unsigned() && depth->get<std::int64_t>() < 0)))
    throw std::invalid_argument("invalid deepest descent");
  progress.defeatedTenthGuardian = json.value("defeated_tenth_guardian", false);
  const auto knownDepth = progress.alpinaQuest >= AlpinaQuest::ReturnToAlpina || progress.defeatedTenthGuardian
      ? alpinaTargetDepth : 0;
  progress.deepestDescent = std::max(knownDepth, json.value("deepest_descent", std::uint64_t{0}));
  progress.readClues = json.value("read_clues", decltype(progress.readClues){});
  progress.completedScenes = json.value("completed_scenes", decltype(progress.completedScenes){});
  progress.storyFlags = json.value("story_flags", decltype(progress.storyFlags){});
  progress.storyCampaign = json.value("story_campaign", false);
  if (const auto novel = json.find("novel"); novel != json.end()) {
    const auto scene = novel->at("scene").get<std::string>();
    const auto& line = novel->at("line");
    if (scene.empty() || !line.is_number_integer() || (!line.is_number_unsigned() && line.get<std::int64_t>() < 0))
      throw std::invalid_argument("invalid novel position");
    progress.novel = NovelPosition{scene, line.get<std::size_t>()};
  }
  progress.tookLibraryRadio = json.value("took_library_radio", progress.power != MansionPower::Off || progress.metHoshi);
  if (!json.contains("took_library_radio") && progress.tookLibraryRadio) {
    progress.completedScenes.emplace("alpina_contact");
    progress.completedScenes.emplace("alpina_power");
    progress.completedScenes.emplace("alpina_second_panel");
  }
  progress.litSections = json.value("lit_sections", decltype(progress.litSections){});
  progress.introduced = json.value("introduced", false);
  progress.herbsReady = json.value("herbs_ready", true);
  progress.hasHerbs = json.value("herbs", false);
  progress.hasTea = json.value("tea", false);
  progress.provisions = {std::clamp(json.value("meals", 0), 0, provisionLimit),
                         std::clamp(json.value("speed_drinks", 0), 0, provisionLimit)};
  progress.boughtHeart = json.value("bought_heart", false);
  progress.spheres = {std::clamp(json.value("medium", 0), 0, 999),
                      std::clamp(json.value("large", 0), 0, 999)};
  progress.passages = json.value("passages", decltype(progress.passages){});
  progress.defeatedGhosts = json.value("defeated_ghosts", decltype(progress.defeatedGhosts){});
}

void to_json(nlohmann::json& json, const CourtyardProgress& progress) {
  json = {{"version", 1}, {"power", static_cast<int>(progress.power)}, {"took_library_radio", progress.tookLibraryRadio},
          {"inspected_front", progress.inspectedFront}, {"met_hoshi", progress.metHoshi},
          {"cabinet_moved", progress.cabinetMoved}, {"heard_radio", progress.heardRadio},
          {"escaped_darkness", progress.escapedDarkness}, {"has_mari_key", progress.hasMariKey},
          {"alpina_quest", static_cast<int>(progress.alpinaQuest)},
          {"deepest_descent", progress.deepestDescent}, {"defeated_tenth_guardian", progress.defeatedTenthGuardian},
          {"read_clues", progress.readClues}, {"completed_scenes", progress.completedScenes},
          {"story_flags", progress.storyFlags}, {"story_campaign", progress.storyCampaign},
          {"lit_sections", progress.litSections}, {"introduced", progress.introduced},
          {"herbs_ready", progress.herbsReady}, {"herbs", progress.hasHerbs},
          {"tea", progress.hasTea}, {"meals", progress.count(Provision::Meal)},
          {"speed_drinks", progress.count(Provision::SpeedDrink)}, {"bought_heart", progress.boughtHeart},
          {"medium", progress.count(CourtyardSphere::Medium)},
          {"large", progress.count(CourtyardSphere::Large)}, {"passages", progress.passages},
          {"defeated_ghosts", progress.defeatedGhosts}};
  if (progress.novel) json["novel"] = {{"scene", progress.novel->scene}, {"line", progress.novel->line}};
}

std::optional<CourtyardProgress> CourtyardProgress::load(const std::filesystem::path& path) {
  std::ifstream input(path);
  if (!input) return {};
  try {
    const auto json = nlohmann::json::parse(input);
    if (json.value("version", 0) != 1) return {};
    return json.get<CourtyardProgress>();
  } catch (const std::exception& e) {
    log_warn("Courtyard progress: %s", e.what());
    return {};
  }
}

}  // namespace vz
