#include "Exploration/inventory_panel.h"

#include <cmath>

#include "Engine/localization.h"
#include "Engine/text.h"
#include "Engine/ui.h"
#include "Exploration/pixel_ui.h"

namespace vz {
namespace {

std::string_view item_name(InventoryItem item) {
  switch (item) {
    case InventoryItem::Lamp: return source_text("Lamp");
    case InventoryItem::Flashlight: return source_text("Flashlight");
    case InventoryItem::None: return source_text("Empty");
  }
  return {};
}

void draw_item(SDL_Renderer* renderer, InventoryItem item, float x, float y, float unit) {
  const auto fill = [&](float offsetX, float offsetY, float width, float height, Color color) {
    ui::fill(renderer, {x + offsetX * unit, y + offsetY * unit, width * unit, height * unit}, color);
  };
  constexpr Color shadow{37, 28, 29}, brass{175, 115, 64}, metal{103, 116, 130}, glass{255, 227, 151};
  if (item == InventoryItem::Lamp) {
    fill(5, 0, 6, 2, shadow);
    fill(4, 1, 2, 4, brass);
    fill(10, 1, 2, 4, brass);
    fill(4, 4, 8, 2, shadow);
    fill(3, 6, 10, 7, brass);
    fill(5, 6, 6, 7, {204, 148, 79});
    fill(6, 7, 4, 5, glass);
    fill(7, 8, 2, 3, {255, 250, 198});
    fill(3, 13, 10, 2, shadow);
    fill(4, 13, 8, 1, brass);
  } else if (item == InventoryItem::Flashlight) {
    fill(2, 5, 12, 6, shadow);
    fill(0, 6, 3, 4, metal);
    fill(13, 6, 3, 4, metal);
    fill(4, 3, 8, 9, metal);
    fill(5, 5, 6, 6, {62, 69, 84});
    fill(6, 6, 4, 4, {240, 216, 154});
    fill(7, 6, 2, 2, {255, 249, 201});
    fill(5, 12, 6, 1, shadow);
  }
}

}  // namespace

InventoryPanel::InventoryPanel(int canvasWidth, int canvasHeight)
    : view_{0, 0, float(canvasWidth), float(canvasHeight)},
      box_{std::floor((canvasWidth - 344.f) / 2), std::floor((canvasHeight - 188.f) / 2), 344, 188} {}

Rect InventoryPanel::slot_rect(std::size_t slot) const {
  if (slot < Inventory::carriedCount) return {box_.x + 14 + slot * 80.f, box_.y + 49, 76, 48};
  return {box_.x + 14 + (slot - Inventory::head) * 160.f, box_.y + 123, 156, 37};
}

Rect InventoryPanel::close_rect() const {
  return {box_.x + box_.w - 42, box_.y + 10, 28, 14};
}

bool InventoryPanel::closing(const App::Frame& frame) const {
  return frame.key == App::Key::Tab || frame.key == App::Key::Escape ||
         (frame.click && close_rect().contains(frame.mouseX, frame.mouseY));
}

bool InventoryPanel::update(const App::Frame& frame, Inventory& inventory) {
  using Key = App::Key;
  if (frame.key == Key::Left || frame.key == Key::Right) {
    const bool carried = focus_ < Inventory::carriedCount;
    const std::size_t start = carried ? 0 : Inventory::head;
    const std::size_t count = carried ? Inventory::carriedCount : Inventory::slotCount - Inventory::head;
    focus_ = start + (focus_ - start + (frame.key == Key::Left ? count - 1 : 1)) % count;
  } else if (frame.key == Key::Down && focus_ < Inventory::carriedCount) {
    focus_ = Inventory::head + focus_ / 2;
  } else if (frame.key == Key::Up && focus_ >= Inventory::head) {
    focus_ = (focus_ - Inventory::head) * 2;
  }

  bool activate = frame.key == Key::Enter;
  if (frame.click) {
    for (std::size_t slot = 0; slot < Inventory::slotCount; ++slot) {
      if (!slot_rect(slot).contains(frame.mouseX, frame.mouseY)) continue;
      focus_ = slot;
      activate = true;
      break;
    }
  }
  if (!activate) return false;
  notice_ = {};
  if (!held_) {
    if (inventory.item(focus_) != InventoryItem::None) held_ = focus_;
    return false;
  }
  if (*held_ == focus_) {
    held_.reset();
    return false;
  }
  if (!inventory.move(*held_, focus_)) {
    notice_ = source_text("The lamp can only be held in your hand.");
    return false;
  }
  held_.reset();
  return true;
}

void InventoryPanel::show_save_failure() {
  notice_ = source_text("Equipment changes are saved for this session only.");
}

void InventoryPanel::draw(SDL_Renderer* renderer, TextRenderer& text, const Localization& locale,
                          const App::Frame& frame, const Inventory& inventory) const {
  SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
  ui::fill(renderer, view_, {5, 9, 20, 162});
  pixel_ui::panel(renderer, box_);
  auto* body = text.body();
  auto* small = text.small();
  const auto print = [&](TTF_Font* font, std::string_view key, float x, float y, Color color) {
    text.draw_line(renderer, font, locale.get(key), x, y, color);
  };
  print(body, source_text("Inventory"), box_.x + 14, box_.y + 11, pixel_ui::amber);
  pixel_ui::keycap(renderer, text, close_rect(), "Tab");
  ui::fill(renderer, {box_.x + 14, box_.y + 29, box_.w - 28, 1}, pixel_ui::mutedBrass);
  print(small, source_text("Items"), box_.x + 14, box_.y + 35, pixel_ui::mutedPaper);
  print(small, source_text("Equipment"), box_.x + 14, box_.y + 109, pixel_ui::mutedPaper);

  for (std::size_t slot = 0; slot < Inventory::slotCount; ++slot) {
    const Rect tile = slot_rect(slot);
    const auto item = inventory.item(slot);
    const bool selected = held_ == slot;
    const bool focused = focus_ == slot || tile.contains(frame.mouseX, frame.mouseY);
    const bool destination = held_ && inventory.can_move(*held_, slot);
    Color edge = pixel_ui::mutedBrass;
    if (selected || focused) edge = pixel_ui::amber;
    else if (destination) edge = pixel_ui::teal;
    pixel_ui::panel(renderer, tile, selected ? Color{56, 42, 37} : Color{27, 29, 38}, edge);

    const auto label = item_name(item);
    const Color nameColor = item == InventoryItem::None ? pixel_ui::mutedPaper : pixel_ui::paper;
    if (slot < Inventory::carriedCount) {
      const auto width = text.measure(small, locale.get(label));
      draw_item(renderer, item, tile.x + 22, tile.y + 3, 2);
      print(small, label, tile.x + std::floor((tile.w - width) / 2), tile.y + 34, nameColor);
    } else {
      draw_item(renderer, item, tile.x + 5, tile.y + 3, 2);
      print(small, slot == Inventory::head ? source_text("Head") : source_text("Hand"), tile.x + 39, tile.y + 5, pixel_ui::mutedPaper);
      print(body, label, tile.x + 39, tile.y + 17, nameColor);
    }
  }
  const float footer = box_.y + box_.h - 20;
  if (!notice_.empty()) print(small, notice_, box_.x + 14, footer + 2, pixel_ui::amber);
  else {
    pixel_ui::keycap(renderer, text, {box_.x + 14, footer, 44, 13}, "Enter");
    print(small, held_ ? source_text("Move") : source_text("Select"), box_.x + 64, footer + 2, pixel_ui::paper);
  }
}

}  // namespace vz
