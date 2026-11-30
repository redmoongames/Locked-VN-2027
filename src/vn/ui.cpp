#include "vn/ui.h"

#include <algorithm>

namespace vz::ui {

void fill(SDL_Renderer* r, Rect rect, Color color) {
  SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
  SDL_SetRenderDrawColor(r, color.r, color.g, color.b, color.a);
  const SDL_FRect fr{rect.x, rect.y, rect.w, rect.h};
  SDL_RenderFillRect(r, &fr);
}

void border(SDL_Renderer* r, Rect rect, Color color, float thickness) {
  SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
  SDL_SetRenderDrawColor(r, color.r, color.g, color.b, color.a);
  const SDL_FRect top{rect.x, rect.y, rect.w, thickness};
  const SDL_FRect bottom{rect.x, rect.y + rect.h - thickness, rect.w, thickness};
  const SDL_FRect left{rect.x, rect.y, thickness, rect.h};
  const SDL_FRect right{rect.x + rect.w - thickness, rect.y, thickness, rect.h};
  SDL_RenderFillRect(r, &top);
  SDL_RenderFillRect(r, &bottom);
  SDL_RenderFillRect(r, &left);
  SDL_RenderFillRect(r, &right);
}

void button(SDL_Renderer* r, TextRenderer& text, Rect rect, const std::string& label, bool hovered,
            bool enabled, bool focused, int fontSize) {
  const Color base = enabled ? Color::rgb(16, 18, 24, 190) : Color::rgb(16, 18, 24, 120);
  const Color hover = enabled ? Color::rgb(46, 30, 34, 230) : base;
  fill(r, rect, hovered && enabled ? hover : base);
  if (hovered || focused) {
    fill(r, Rect(rect.x, rect.y, 6.0f, rect.h), Color::rgb(224, 66, 63));
  }
  border(r, rect, enabled ? Color::rgb(255, 255, 255, 60) : Color::rgb(255, 255, 255, 20), 1.5f);
  TTF_Font* font = text.regular(fontSize);
  const Color color = enabled ? Color::rgb(245, 245, 245) : Color::rgb(150, 150, 150);
  text_center(r, text, font, label, rect, color, static_cast<float>(fontSize) * 1.2f);
}

void text_center(SDL_Renderer* r, TextRenderer& text, TTF_Font* font, const std::string& str,
                 Rect rect, Color color, float lineHeight) {
  const TextLayout layout = text.layout(font, str, rect.w - 24.0f);
  const float total = static_cast<float>(layout.lines.size()) * lineHeight;
  float y = rect.y + (rect.h - total) * 0.5f - 4.0f;
  for (const auto& line : layout.lines) {
    const float w = text.measure(font, line);
    text.draw_line(r, font, line, rect.x + (rect.w - w) * 0.5f, y, color);
    y += lineHeight;
  }
}

void text_left(SDL_Renderer* r, TextRenderer& text, TTF_Font* font, const std::string& str,
               float x, float y, Color color) {
  text.draw_line(r, font, str, x, y, color);
}

void text_right(SDL_Renderer* r, TextRenderer& text, TTF_Font* font, const std::string& str,
                float right, float y, Color color) {
  const float w = text.measure(font, str);
  text.draw_line(r, font, str, right - w, y, color);
}

}  // namespace vz::ui
