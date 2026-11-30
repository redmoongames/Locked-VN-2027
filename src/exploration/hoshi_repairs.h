#pragma once

#include <cstddef>
#include <filesystem>
#include <span>
#include <string_view>

namespace vz {

class Audio;

enum class RepairProp { None, Floor, Bed, Lantern, Window, KitchenLeak, KitchenFloor, KitchenPile, MariBed };

RepairProp repair_prop(std::string_view name);

struct RepairClip {
  int first, last;
  float frameSeconds;
};

struct RepairAction {
  RepairProp prop;
  std::span<const RepairClip> clips;
  int orbCost;
  const char* prompt;
  const char* result;
};

class HoshiRepairs {
 public:
  static constexpr int max_memory_orbs = 5;
  static int frame_count(RepairProp prop);

  void load(const std::filesystem::path& path);
  bool save() const;
  void reset();
  int memory_orbs() const { return memoryOrbs_; }
  void set_memory_orbs(int count);
  const RepairAction* next(RepairProp prop) const;
  bool start(RepairProp prop);
  const RepairAction* advance(float dt, bool skip, Audio& audio);
  bool active() const { return active_ != nullptr; }
  int frame(RepairProp prop) const;
  float lantern_light() const;

 private:
  std::filesystem::path path_;
  bool floor_ = false, lantern_ = false, mariBed_ = false;
  int bed_ = 0, window_ = 0, memoryOrbs_ = 0;
  unsigned kitchen_ = 0;
  const RepairAction* active_ = nullptr;
  std::size_t clipIndex_ = 0;
  float elapsed_ = 0;
};

}  // namespace vz
