#include "Exploration/pixel_ui.h"

#include <cmath>

#include "Engine/ui.h"

namespace vz::pixel_ui {
namespace {

void stepped_rect(SDL_Renderer* renderer, Rect box, Color color, float cut) {
  ui::fill(renderer, {box.x, box.y + cut, box.w, box.h - 2 * cut}, color);
  for (int row = 0; row < cut; ++row) {
    const float inset = cut - row;
    ui::fill(renderer, {box.x + inset, box.y + row, box.w - 2 * inset, 1}, color);
    ui::fill(renderer, {box.x + inset, box.y + box.h - row - 1, box.w - 2 * inset, 1}, color);
  }
}

}  // namespace

void panel(SDL_Renderer* renderer, Rect box, Color background, Color edge) {
  box = {std::round(box.x), std::round(box.y), std::round(box.w), std::round(box.h)};
  stepped_rect(renderer, {box.x + 1, box.y + 2, box.w, box.h}, {4, 5, 9, 185}, 3);
  stepped_rect(renderer, box, edge, 3);
  stepped_rect(renderer, {box.x + 1, box.y + 1, box.w - 2, box.h - 2}, background, 2);
}

void keycap(SDL_Renderer* renderer, TextRenderer& text, Rect box, std::string_view label) {
  ui::fill(renderer, box, {41, 32, 32});
  ui::border(renderer, box, brass, 1);
  auto* font = text.small();
  text.draw_line(renderer, font, label,
                 box.x + std::floor((box.w - text.measure(font, label)) / 2),
                 box.y + std::floor((box.h - TTF_GetFontHeight(font)) / 2), amber);
}

void orb(SDL_Renderer* renderer, float x, float y, bool filled) {
  const Color rim = filled ? Color{160, 181, 203} : Color{75, 96, 103};
  ui::fill(renderer, {x + 2, y, 3, 7}, rim);
  ui::fill(renderer, {x + 1, y + 1, 5, 5}, rim);
  ui::fill(renderer, {x, y + 2, 7, 3}, rim);
  ui::fill(renderer, {x + 2, y + 2, 3, 3}, filled ? Color{255, 255, 255} : Color{25, 30, 39});
  if (filled) ui::fill(renderer, {x + 2, y + 1, 2, 1}, {233, 241, 252});
}

void chevron(SDL_Renderer* renderer, float x, float y) {
  ui::fill(renderer, {x, y, 1, 1}, amber);
  ui::fill(renderer, {x + 4, y, 1, 1}, amber);
  ui::fill(renderer, {x + 1, y + 1, 3, 1}, amber);
  ui::fill(renderer, {x + 2, y + 2, 1, 1}, amber);
}

}  // namespace vz::pixel_ui
