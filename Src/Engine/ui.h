#pragma once

#include <SDL3/SDL.h>

#include "Engine/core.h"

namespace vz::ui {

void fill(SDL_Renderer*, Rect, Color);
void border(SDL_Renderer*, Rect, Color, float thickness = 2.0f);

}  // namespace vz::ui
