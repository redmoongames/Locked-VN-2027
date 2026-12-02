#include <SDL3/SDL.h>

#include "exploration/hoshi_repairs.h"

#include "engine/audio.h"
#include "engine/localization.h"
#include "engine/location_paths.h"
#include "exploration/courtyard_progress.h"
#include "json.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>

namespace vz {
namespace {

constexpr RepairClip floorClip{0, 13, .085f};
constexpr RepairAction floor{RepairProp::Floor, {&floorClip, 1}, 1,
                             source_text("Repair the floor"), source_text("The floor won’t give way anymore.")};
constexpr std::array bedClips{
    RepairClip{0, 15, .09f},
    RepairClip{15, 32, .085f},
};
constexpr int bedDone = static_cast<int>(bedClips.size());
constexpr auto bedResult = source_text("Hoshi: “Now there’s somewhere to rest.”");
constexpr std::array bedActions{
    RepairAction{RepairProp::Bed, bedClips, 2, source_text("Repair the bed"), bedResult},
    RepairAction{RepairProp::Bed, std::span(bedClips).subspan(1), 1, source_text("Make the bed"), bedResult},
};
constexpr std::array mariBedClips{
    RepairClip{0, 13, .085f},
    RepairClip{13, 28, .10f},
};
constexpr RepairAction mariBed{RepairProp::MariBed, mariBedClips, 1, source_text("Repair Mari’s bed"),
                               source_text("Mari: “Blue suits her.”")};
constexpr RepairClip lanternClip{0, 13, .09f};
constexpr RepairAction lantern{RepairProp::Lantern, {&lanternClip, 1}, 1,
                               source_text("Repair the lantern"), source_text("The lantern is lit again.")};
constexpr std::array windowClips{
    RepairClip{0, 10, .09f},
    RepairClip{10, 21, .10f},
    RepairClip{21, 29, .094f},
    RepairClip{29, 39, .09f},
};
constexpr int windowDone = static_cast<int>(windowClips.size());
constexpr RepairAction window_action(std::size_t stage, int orbCost, const char* prompt) {
  return {RepairProp::Window, std::span(windowClips).subspan(stage), orbCost, prompt,
          source_text("Moonlight falls across the floor.")};
}
constexpr std::array windowActions{
    window_action(0, 1, source_text("Repair the window")),
    window_action(1, 1, source_text("Repair the window")),
    window_action(2, 0, source_text("Open the curtains")),
    window_action(3, 0, source_text("Raise the roller blind")),
};
constexpr int ignition = 8;
constexpr RepairClip kitchenLeakClip{0, 7, .10f};
constexpr RepairClip kitchenFloorClip{0, 9, .09f};
constexpr RepairClip kitchenPileClip{0, 8, .10f};
constexpr std::array kitchenActions{
    RepairAction{RepairProp::KitchenLeak, {&kitchenLeakClip, 1}, 0,
                 source_text("Fix the leak"), source_text("The pipe no longer leaks.")},
    RepairAction{RepairProp::KitchenFloor, {&kitchenFloorClip, 1}, 0,
                 source_text("Repair tiles and backsplash"), source_text("The floor is dry. Mari turns on the work lamp.")},
    RepairAction{RepairProp::KitchenPile, {&kitchenPileClip, 1}, 0,
                 source_text("Clear the piled furniture"), source_text("The path along the left wall is clear again."), 1},
};

constexpr auto kitchen_index(RepairProp prop) {
  return static_cast<unsigned>(prop) - static_cast<unsigned>(RepairProp::KitchenLeak);
}

}  // namespace

RepairProp repair_prop(std::string_view name) {
  if (name == "floor") return RepairProp::Floor;
  if (name == "bed") return RepairProp::Bed;
  if (name == "lantern") return RepairProp::Lantern;
  if (name == "window") return RepairProp::Window;
  if (name == "kitchen_leak") return RepairProp::KitchenLeak;
  if (name == "kitchen_floor") return RepairProp::KitchenFloor;
  if (name == "kitchen_pile") return RepairProp::KitchenPile;
  if (name == "mari_bed") return RepairProp::MariBed;
  return RepairProp::None;
}

int HoshiRepairs::frame_count(RepairProp prop) {
  switch (prop) {
    case RepairProp::Floor: return floorClip.last + 1;
    case RepairProp::Bed: return bedClips.back().last + 1;
    case RepairProp::MariBed: return mariBedClips.back().last + 1;
    case RepairProp::Lantern: return lanternClip.last + 1;
    case RepairProp::Window: return windowClips.back().last + 1;
    default: {
      const auto i = kitchen_index(prop);
      return i < kitchenActions.size() ? kitchenActions[i].clips.back().last + 1 : 0;
    }
  }
}

void HoshiRepairs::open_empty(const std::filesystem::path& path, bool courtyard) {
  courtyard_.reset();
  reset();
  path_ = path;
  if (courtyard) courtyard_.emplace();
}

SaveStatus HoshiRepairs::load(const std::filesystem::path& path, bool courtyard, bool migrate) {
  open_empty(path, courtyard);
  if (path_.empty()) return SaveStatus::Empty;
  bool embedded = false;
  auto status = SaveStatus::Empty;
  std::error_code error;
  std::ifstream input(path_);
  if (!input && (std::filesystem::exists(path_, error) || error)) return SaveStatus::Unreadable;
  if (input) try {
    const auto data = nlohmann::json::parse(input);
    const int version = data.value("version", 0);
    if (version < 1 || version > 4) return SaveStatus::Unreadable;
    const bool floorDone = data.value("floor", false);
    const bool lanternDone = data.value("lantern", false);
    const int bedStage = std::clamp(data.value("bed", 0), 0, bedDone);
    const int windowStage = std::clamp(data.value("window", 0), 0, version == 1 ? 2 : windowDone);
    const auto kitchenStage = static_cast<unsigned>(std::clamp(data.value("kitchen", 0), 0, 7));
    const bool mariBedDone = data.value("mari_bed", false);
    auto unlocks = data.value("courtyard_unlocks", decltype(courtyardUnlocks_){});
    const bool courtyardImported = data.value("courtyard_imported", false);
    const int stars = data.value("memory_stars", 0);
    const int orbs = data.value("memory_orbs", 0);
    const auto inventory = data.value("inventory", Inventory{});
    if (courtyard && data.contains("courtyard")) {
      courtyard_ = data.at("courtyard").get<CourtyardProgress>();
      embedded = true;
    }
    set_memory_orbs(orbs);
    set_memory_stars(stars);
    courtyardUnlocks_ = std::move(unlocks);
    courtyardImported_ = courtyardImported;
    floor_ = floorDone;
    lantern_ = lanternDone;
    bed_ = bedStage;
    window_ = version == 1 && windowStage == 2 ? windowDone : windowStage;
    kitchen_ = kitchenStage;
    mariBed_ = mariBedDone;
    inventory_ = inventory;
    status = SaveStatus::Ready;
  } catch (const std::exception& e) {
    std::cerr << "Hoshi repair progress: " << e.what() << '\n';
    return SaveStatus::Unreadable;
  }
  if (courtyard && !embedded) {
    auto legacy = path_;
    legacy += ".routes.json";
    if (auto progress = CourtyardProgress::load(legacy)) {
      courtyard_ = std::move(progress);
      if (import_courtyard_progress(*courtyard_) && migrate && !save())
        std::cerr << "Could not migrate courtyard progress\n";
      status = SaveStatus::Ready;
    } else if (status == SaveStatus::Empty && (std::filesystem::exists(legacy, error) || error)) {
      status = SaveStatus::Unreadable;
    }
  }
  return status;
}

bool HoshiRepairs::save() const {
  if (path_.empty()) return false;
  nlohmann::json data{{"version", courtyard_ ? 4 : 3}, {"floor", floor_}, {"bed", bed_}, {"lantern", lantern_},
                            {"window", window_}, {"memory_orbs", memoryOrbs_}, {"kitchen", kitchen_},
                            {"mari_bed", mariBed_}, {"memory_stars", memoryStars_},
                            {"courtyard_imported", courtyardImported_}, {"courtyard_unlocks", courtyardUnlocks_},
                            {"inventory", inventory_}};
  if (courtyard_) data["courtyard"] = *courtyard_;
  auto temporary = path_;
  temporary += "." + std::to_string(SDL_GetPerformanceCounter()) + ".tmp";
  std::ofstream output(temporary, std::ios::trunc);
  output << data.dump(2) << '\n';
  output.close();
  if (output && SDL_RenamePath(location_paths::utf8(temporary).c_str(), location_paths::utf8(path_).c_str()))
    return true;
  std::error_code error;
  std::filesystem::remove(temporary, error);
  return false;
}

void HoshiRepairs::reset() {
  if (courtyard_) courtyard_.emplace();
  inventory_ = {};
  floor_ = lantern_ = mariBed_ = false;
  bed_ = window_ = memoryOrbs_ = memoryStars_ = 0;
  courtyardImported_ = false;
  courtyardUnlocks_.clear();
  kitchen_ = 0;
  active_ = nullptr;
  elapsed_ = 0;
}

bool HoshiRepairs::save_inventory(Inventory inventory) {
  if (inventory_ == inventory) return true;
  inventory_ = inventory;
  return save();
}

bool HoshiRepairs::reset_progress() {
  auto next = *this;
  next.reset();
  if (!next.save()) return false;
  *this = std::move(next);
  return true;
}

void HoshiRepairs::set_memory_orbs(int count) {
  memoryOrbs_ = std::clamp(count, 0, max_memory_orbs);
}

void HoshiRepairs::set_memory_stars(int count) {
  memoryStars_ = std::clamp(count, 0, max_memory_stars);
}

bool HoshiRepairs::import_courtyard_progress(const CourtyardProgress& progress) {
  if (courtyardImported_) return false;
  const int medium = progress.count(CourtyardSphere::Medium);
  const int large = progress.count(CourtyardSphere::Large);
  if (progress.passages.empty() && !progress.boughtHeart && !medium && !large) return false;
  courtyardUnlocks_.insert(progress.passages.begin(), progress.passages.end());
  if (progress.boughtHeart) courtyardUnlocks_.insert("heart");
  set_memory_orbs(memoryOrbs_ + 2 * medium);
  set_memory_stars(memoryStars_ + large);
  courtyardImported_ = true;
  return true;
}

bool HoshiRepairs::buy_courtyard_unlock(const std::string& id, int orbCost, int starCost) {
  if (courtyard_unlocked(id) || memoryOrbs_ < orbCost || memoryStars_ < starCost) return false;
  auto next = *this;
  next.courtyardUnlocks_.insert(id);
  next.memoryOrbs_ -= orbCost;
  next.memoryStars_ -= starCost;
  if (!next.save()) return false;
  *this = std::move(next);
  return true;
}

bool HoshiRepairs::commit_courtyard(CourtyardProgress progress, int orbCost) {
  if (!courtyard_ || orbCost < 0 || memoryOrbs_ < orbCost) return false;
  auto next = *this;
  next.courtyard_ = std::move(progress);
  next.memoryOrbs_ -= orbCost;
  if (!next.save()) return false;
  *this = std::move(next);
  return true;
}

const RepairAction* HoshiRepairs::next(RepairProp prop) const {
  switch (prop) {
    case RepairProp::Floor: return floor_ ? nullptr : &floor;
    case RepairProp::Bed: return bed_ < bedDone ? &bedActions[bed_] : nullptr;
    case RepairProp::MariBed: return mariBed_ ? nullptr : &mariBed;
    case RepairProp::Lantern: return lantern_ ? nullptr : &lantern;
    case RepairProp::Window: return window_ < windowDone ? &windowActions[window_] : nullptr;
    default: {
      const auto i = kitchen_index(prop);
      return i < kitchenActions.size() && !(kitchen_ & (1u << i)) ? &kitchenActions[i] : nullptr;
    }
  }
}

bool HoshiRepairs::start(RepairProp prop) {
  if (active_) return false;
  const auto* action = next(prop);
  if (!action || memoryOrbs_ < action->orbCost || memoryStars_ < action->starCost) return false;
  active_ = action;
  clipIndex_ = 0;
  elapsed_ = 0;
  return true;
}

int HoshiRepairs::frame(RepairProp prop) const {
  if (active_ && active_->prop == prop) {
    const auto& clip = active_->clips[clipIndex_];
    return std::min(clip.last, clip.first + int(elapsed_ / clip.frameSeconds));
  }
  switch (prop) {
    case RepairProp::Floor: return floor_ ? floorClip.last : 0;
    case RepairProp::Bed: return bed_ ? bedClips[bed_ - 1].last : 0;
    case RepairProp::MariBed: return mariBed_ ? mariBedClips.back().last : 0;
    case RepairProp::Lantern: return lantern_ ? lanternClip.last : 0;
    case RepairProp::Window: return window_ ? windowClips[window_ - 1].last : 0;
    default: {
      const auto i = kitchen_index(prop);
      return i < kitchenActions.size() && (kitchen_ & (1u << i)) ? kitchenActions[i].clips.back().last : 0;
    }
  }
}

const RepairAction* HoshiRepairs::advance(float dt, bool skip, Audio& audio) {
  if (!active_) return nullptr;
  const auto* action = active_;
  while (!skip) {
    const auto& clip = action->clips[clipIndex_];
    const int previous = frame(action->prop);
    elapsed_ += dt;
    const int current = frame(action->prop);
    const auto cue = [&](int at, const char* sound) {
      if (previous < at && current >= at) audio.play_sound(sound);
    };
    if (&clip == &floorClip) {
      cue(5, "Wood");
      cue(10, "door_knock");
    } else if (&clip == &bedClips.front()) {
      cue(4, "Wood");
      cue(10, "door_knock");
    } else if (&clip == &mariBedClips.front()) {
      cue(5, "Wood");
      cue(11, "door_knock");
    } else if (&clip == &lanternClip) {
      cue(ignition, "Flash_Light");
    } else if (&clip == &windowClips[0]) {
      cue(2, "Wood");
      cue(7, "door_knock");
    } else if (&clip == &windowClips[1]) {
      cue(14, "door_knock");
    } else if (action->prop == RepairProp::KitchenPile) {
      cue(3, "Wood");
    } else if (action->prop == RepairProp::KitchenLeak || action->prop == RepairProp::KitchenFloor) {
      cue(4, "Metal_Dropped_Lingering");
    }
    const float duration = (clip.last - clip.first + 1) * clip.frameSeconds;
    if (elapsed_ < duration) return nullptr;
    if (++clipIndex_ == action->clips.size()) break;
    dt = elapsed_ - duration;
    elapsed_ = 0;
  }
  switch (action->prop) {
    case RepairProp::Floor: floor_ = true; break;
    case RepairProp::Bed: bed_ = bedDone; break;
    case RepairProp::MariBed: mariBed_ = true; break;
    case RepairProp::Lantern: lantern_ = true; break;
    case RepairProp::Window: window_ = windowDone; break;
    default: {
      const auto i = kitchen_index(action->prop);
      if (i < kitchenActions.size()) kitchen_ |= 1u << i;
    }
  }
  memoryOrbs_ -= action->orbCost;
  memoryStars_ -= action->starCost;
  active_ = nullptr;
  return action;
}

float HoshiRepairs::lantern_light() const {
  constexpr float levels[]{.24f, .55f, .38f, .83f, .92f, 1.f};
  const int index = frame(RepairProp::Lantern);
  return index < ignition ? 0.f : levels[index - ignition];
}

}  // namespace vz
