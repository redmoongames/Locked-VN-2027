#pragma once

#include "engine/app.h"
#include "exploration/inventory.h"

#include <optional>
#include <string_view>

namespace vz {

class Localization;
class TextRenderer;

class InventoryPanel {
 public:
  InventoryPanel(int canvasWidth, int canvasHeight);
  bool closing(const App::Frame& frame) const;
  bool update(const App::Frame& frame, Inventory& inventory);
  void show_save_failure();
  void draw(SDL_Renderer*, TextRenderer&, const Localization&, const App::Frame&, const Inventory&) const;

 private:
  Rect slot_rect(std::size_t slot) const;
  Rect close_rect() const;

  Rect view_, box_;
  std::size_t focus_ = 0;
  std::optional<std::size_t> held_;
  std::string_view notice_;
};

}  // namespace vz
