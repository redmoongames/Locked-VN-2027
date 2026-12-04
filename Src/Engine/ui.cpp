#include "Engine/ui.h"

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

}  // namespace vz::ui
