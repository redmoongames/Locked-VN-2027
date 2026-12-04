#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <set>
#include <string>

#include "json.hpp"
#include "Exploration/dialogue.h"

namespace vz {

enum class CourtyardSphere { Medium, Large };
enum class MansionPower { Off, FirstPanel, BothPanels };
enum class AlpinaQuest { NotStarted, ReachTenthFloor, ReturnToAlpina, MovedIn };
inline constexpr std::uint64_t alpinaTargetDepth = 10;
enum class Provision { Meal, SpeedDrink };
inline constexpr int provisionLimit = 3;

struct CourtyardProgress {
  MansionPower power = MansionPower::Off;
  bool tookLibraryRadio = false;
  bool inspectedFront = false;
  bool metHoshi = false;
  bool cabinetMoved = false;
  bool heardRadio = false;
  bool escapedDarkness = false;
  bool hasMariKey = false;
  AlpinaQuest alpinaQuest = AlpinaQuest::NotStarted;
  std::uint64_t deepestDescent = 0;
  bool defeatedTenthGuardian = false;
  std::set<std::string, std::less<>> readClues;
  std::set<std::string, std::less<>> completedScenes;
  std::set<std::string, std::less<>> storyFlags;
  bool storyCampaign = false;
  std::optional<NovelPosition> novel;
  std::set<std::string, std::less<>> litSections;
  bool introduced = false;
  bool herbsReady = true;
  bool hasHerbs = false;
  bool hasTea = false;
  std::array<int, 2> provisions{};
  // Older saves stored paid unlocks and their currency alongside these route flags.
  bool boughtHeart = false;
  std::array<int, 2> spheres{};
  std::set<std::string, std::less<>> passages;
  std::set<std::string, std::less<>> defeatedGhosts;

  int count(CourtyardSphere size) const { return spheres[static_cast<std::size_t>(size)]; }
  int count(Provision item) const { return provisions[static_cast<std::size_t>(item)]; }
  bool has_radio() const { return tookLibraryRadio || metHoshi; }
  int door_key_level() const { return alpinaQuest == AlpinaQuest::MovedIn ? 2 : hasMariKey ? 1 : 0; }

  static std::optional<CourtyardProgress> load(const std::filesystem::path& path);
};

void to_json(nlohmann::json& json, const CourtyardProgress& progress);
void from_json(const nlohmann::json& json, CourtyardProgress& progress);

}  // namespace vz
