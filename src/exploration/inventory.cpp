#include "exploration/inventory.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace vz {
namespace {

nlohmann::json encode_item(InventoryItem item) {
  switch (item) {
    case InventoryItem::Lamp: return "lamp";
    case InventoryItem::Flashlight: return "flashlight";
    case InventoryItem::None: return nullptr;
  }
  throw std::runtime_error("invalid inventory item");
}

InventoryItem decode_item(const nlohmann::json& item) {
  if (item.is_null()) return InventoryItem::None;
  if (item == "lamp") return InventoryItem::Lamp;
  if (item == "flashlight") return InventoryItem::Flashlight;
  throw std::runtime_error("unknown inventory item");
}

}  // namespace

bool Inventory::accepts(std::size_t slot, InventoryItem item) {
  return slot != head || item == InventoryItem::None || item == InventoryItem::Flashlight;
}

bool Inventory::can_move(std::size_t from, std::size_t to) const {
  return from < slotCount && to < slotCount && from != to && slots_[from] != InventoryItem::None &&
         accepts(to, slots_[from]) && accepts(from, slots_[to]);
}

bool Inventory::move(std::size_t from, std::size_t to) {
  if (!can_move(from, to)) return false;
  std::swap(slots_[from], slots_[to]);
  return true;
}

bool Inventory::select_light(InventoryItem item) {
  auto next = *this;
  const std::size_t target = item == InventoryItem::Flashlight ? head : hand;
  const auto carriedEnd = next.slots_.begin() + carriedCount;
  for (const auto slot : {head, hand}) {
    if (next.slots_[slot] == InventoryItem::None || (slot == target && next.slots_[slot] == item)) continue;
    const auto empty = std::find(next.slots_.begin(), carriedEnd, InventoryItem::None);
    if (empty == carriedEnd || !next.move(slot, std::size_t(empty - next.slots_.begin()))) return false;
  }
  if (item != InventoryItem::None && next.slots_[target] != item) {
    const auto found = std::find(next.slots_.begin(), carriedEnd, item);
    if (found == carriedEnd || !next.move(std::size_t(found - next.slots_.begin()), target)) return false;
  }
  *this = next;
  return true;
}

void to_json(nlohmann::json& data, const Inventory& inventory) {
  auto carried = nlohmann::json::array();
  for (std::size_t slot = 0; slot < Inventory::carriedCount; ++slot)
    carried.push_back(encode_item(inventory.slots_[slot]));
  data = {{"carried", std::move(carried)}, {"head", encode_item(inventory.slots_[Inventory::head])},
          {"hand", encode_item(inventory.slots_[Inventory::hand])}};
}

void from_json(const nlohmann::json& data, Inventory& inventory) {
  const auto& carried = data.at("carried");
  if (!carried.is_array() || carried.size() != Inventory::carriedCount)
    throw std::runtime_error("invalid inventory slots");
  Inventory next;
  for (std::size_t i = 0; i < Inventory::carriedCount; ++i) next.slots_[i] = decode_item(carried[i]);
  next.slots_[Inventory::head] = decode_item(data.at("head"));
  next.slots_[Inventory::hand] = decode_item(data.at("hand"));
  for (const auto item : {InventoryItem::Lamp, InventoryItem::Flashlight})
    if (std::count(next.slots_.begin(), next.slots_.end(), item) > 1)
      throw std::runtime_error("duplicate inventory item");
  if (!Inventory::accepts(Inventory::head, next.item(Inventory::head)))
    throw std::runtime_error("invalid item in head slot");
  inventory = next;
}

}  // namespace vz
