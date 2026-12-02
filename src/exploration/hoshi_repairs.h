#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>

#include "exploration/courtyard_progress.h"
#include "exploration/inventory.h"

namespace vz {

class Audio;

enum class RepairProp { None, Floor, Bed, Lantern, Window, KitchenLeak, KitchenFloor, KitchenPile, MariBed };
enum class SaveStatus { Empty, Ready, Unreadable };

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
  int starCost = 0;
};

class HoshiRepairs {
 public:
  static constexpr int max_memory_orbs = 999;
  static constexpr int max_memory_stars = 999;
  static int frame_count(RepairProp prop);

  void open_empty(const std::filesystem::path& path, bool courtyard);
  SaveStatus load(const std::filesystem::path& path, bool courtyard = false, bool migrate = true);
  bool save() const;
  void reset();
  bool reset_progress();
  int memory_orbs() const { return memoryOrbs_; }
  void set_memory_orbs(int count);
  int memory_stars() const { return memoryStars_; }
  void set_memory_stars(int count);
  const Inventory& inventory() const { return inventory_; }
  bool save_inventory(Inventory inventory);
  const CourtyardProgress& courtyard_progress() const { return courtyard_.value(); }
  bool commit_courtyard(CourtyardProgress progress, int orbCost = 0);
  bool courtyard_unlocked(std::string_view id) const { return courtyardUnlocks_.contains(id); }
  bool buy_courtyard_unlock(const std::string& id, int orbCost, int starCost);
  const RepairAction* next(RepairProp prop) const;
  bool start(RepairProp prop);
  const RepairAction* advance(float dt, bool skip, Audio& audio);
  bool active() const { return active_ != nullptr; }
  int frame(RepairProp prop) const;
  float lantern_light() const;

 private:
  bool import_courtyard_progress(const CourtyardProgress& progress);
  std::filesystem::path path_;
  std::optional<CourtyardProgress> courtyard_;
  Inventory inventory_;
  bool floor_ = false, lantern_ = false, mariBed_ = false;
  int bed_ = 0, window_ = 0, memoryOrbs_ = 0, memoryStars_ = 0;
  bool courtyardImported_ = false;
  std::set<std::string, std::less<>> courtyardUnlocks_;
  unsigned kitchen_ = 0;
  const RepairAction* active_ = nullptr;
  std::size_t clipIndex_ = 0;
  float elapsed_ = 0;
};

}  // namespace vz
