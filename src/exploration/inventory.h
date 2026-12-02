#pragma once

#include <array>
#include <cstddef>

#include "json.hpp"

namespace vz {

enum class InventoryItem { None, Lamp, Flashlight };

class Inventory {
 public:
  static constexpr std::size_t carriedCount = 4;
  static constexpr std::size_t head = carriedCount;
  static constexpr std::size_t hand = head + 1;
  static constexpr std::size_t slotCount = hand + 1;

  InventoryItem item(std::size_t slot) const { return slots_[slot]; }
  bool can_move(std::size_t from, std::size_t to) const;
  bool move(std::size_t from, std::size_t to);
  bool select_light(InventoryItem item);
  bool operator==(const Inventory&) const = default;

 private:
  static bool accepts(std::size_t slot, InventoryItem item);
  std::array<InventoryItem, slotCount> slots_{InventoryItem::Lamp, InventoryItem::Flashlight};

  friend void to_json(nlohmann::json&, const Inventory&);
  friend void from_json(const nlohmann::json&, Inventory&);
};

}  // namespace vz
