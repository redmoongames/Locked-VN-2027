#include "exploration/hoshi_repairs.h"

#include "engine/audio.h"
#include "json.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>

namespace vz {
namespace {

constexpr RepairClip floorClip{0, 13, .085f};
constexpr RepairAction floor{RepairProp::Floor, {&floorClip, 1}, 1,
                             "Починить пол", "Пол больше не проваливается."};
constexpr std::array bedClips{
    RepairClip{0, 15, .09f},
    RepairClip{15, 32, .085f},
};
constexpr int bedDone = static_cast<int>(bedClips.size());
constexpr char bedResult[] = "Хоши: «Теперь здесь можно отдохнуть».";
constexpr std::array bedActions{
    RepairAction{RepairProp::Bed, bedClips, 2, "Починить кровать", bedResult},
    RepairAction{RepairProp::Bed, std::span(bedClips).subspan(1), 1, "Застелить кровать", bedResult},
};
constexpr std::array mariBedClips{
    RepairClip{0, 13, .085f},
    RepairClip{13, 28, .10f},
};
constexpr RepairAction mariBed{RepairProp::MariBed, mariBedClips, 1, "Починить кровать Мари",
                               "Мари: «Синий ей к лицу»."};
constexpr RepairClip lanternClip{0, 13, .09f};
constexpr RepairAction lantern{RepairProp::Lantern, {&lanternClip, 1}, 1,
                               "Починить фонарь", "Фонарь снова горит."};
constexpr std::array windowClips{
    RepairClip{0, 10, .09f},
    RepairClip{10, 21, .10f},
    RepairClip{21, 29, .094f},
    RepairClip{29, 39, .09f},
};
constexpr int windowDone = static_cast<int>(windowClips.size());
constexpr RepairAction window_action(std::size_t stage, int orbCost, const char* prompt) {
  return {RepairProp::Window, std::span(windowClips).subspan(stage), orbCost, prompt,
          "Лунный свет падает на пол."};
}
constexpr std::array windowActions{
    window_action(0, 1, "Починить окно"),
    window_action(1, 1, "Починить окно"),
    window_action(2, 0, "Открыть шторы"),
    window_action(3, 0, "Поднять рулонную шторку"),
};
constexpr int ignition = 8;
constexpr RepairClip kitchenLeakClip{0, 7, .10f};
constexpr RepairClip kitchenFloorClip{0, 9, .09f};
constexpr RepairClip kitchenPileClip{0, 8, .10f};
constexpr std::array kitchenActions{
    RepairAction{RepairProp::KitchenLeak, {&kitchenLeakClip, 1}, 0,
                 "Устранить протечку", "Труба больше не течёт."},
    RepairAction{RepairProp::KitchenFloor, {&kitchenFloorClip, 1}, 0,
                 "Починить кафель и фартук", "Пол сухой. Мари включает рабочую лампу."},
    RepairAction{RepairProp::KitchenPile, {&kitchenPileClip, 1}, 0,
                 "Разобрать завал мебели", "Вдоль левой стены снова можно пройти."},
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

void HoshiRepairs::load(const std::filesystem::path& path) {
  reset();
  path_ = path;
  if (path_.empty()) return;
  std::ifstream input(path_);
  if (!input) return;
  try {
    const auto data = nlohmann::json::parse(input);
    const int version = data.value("version", 0);
    if (version != 1 && version != 2) return;
    const bool floorDone = data.value("floor", false);
    const bool lanternDone = data.value("lantern", false);
    const int bedStage = std::clamp(data.value("bed", 0), 0, bedDone);
    const int windowStage = std::clamp(data.value("window", 0), 0, version == 1 ? 2 : windowDone);
    const auto kitchenStage = static_cast<unsigned>(std::clamp(data.value("kitchen", 0), 0, 7));
    const bool mariBedDone = data.value("mari_bed", false);
    set_memory_orbs(data.value("memory_orbs", 0));
    floor_ = floorDone;
    lantern_ = lanternDone;
    bed_ = bedStage;
    window_ = version == 1 && windowStage == 2 ? windowDone : windowStage;
    kitchen_ = kitchenStage;
    mariBed_ = mariBedDone;
  } catch (const nlohmann::json::exception& e) {
    std::cerr << "Hoshi repair progress: " << e.what() << '\n';
  }
}

bool HoshiRepairs::save() const {
  if (path_.empty()) return false;
  const nlohmann::json data{{"version", 2}, {"floor", floor_}, {"bed", bed_}, {"lantern", lantern_},
                            {"window", window_}, {"memory_orbs", memoryOrbs_}, {"kitchen", kitchen_},
                            {"mari_bed", mariBed_}};
  auto temporary = path_;
  temporary += "." + std::to_string(SDL_GetPerformanceCounter()) + ".tmp";
  std::ofstream output(temporary, std::ios::trunc);
  output << data.dump(2) << '\n';
  output.close();
  if (output && SDL_RenamePath(temporary.string().c_str(), path_.string().c_str())) return true;
  std::error_code error;
  std::filesystem::remove(temporary, error);
  return false;
}

void HoshiRepairs::reset() {
  floor_ = lantern_ = mariBed_ = false;
  bed_ = window_ = memoryOrbs_ = 0;
  kitchen_ = 0;
  active_ = nullptr;
  elapsed_ = 0;
}

void HoshiRepairs::set_memory_orbs(int count) {
  memoryOrbs_ = std::clamp(count, 0, max_memory_orbs);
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
  if (!action || memoryOrbs_ < action->orbCost) return false;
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
  active_ = nullptr;
  return action;
}

float HoshiRepairs::lantern_light() const {
  constexpr float levels[]{.24f, .55f, .38f, .83f, .92f, 1.f};
  const int index = frame(RepairProp::Lantern);
  return index < ignition ? 0.f : levels[index - ignition];
}

}  // namespace vz
