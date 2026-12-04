#pragma once

#include "Engine/core.h"
#include "Engine/text.h"

namespace vz::pixel_ui {

inline constexpr Color ink{17, 18, 26, 250};
inline constexpr Color brass{141, 108, 75};
inline constexpr Color mutedBrass{85, 68, 61};
inline constexpr Color paper{249, 235, 213};
inline constexpr Color mutedPaper{181, 167, 155};
inline constexpr Color amber{247, 191, 122};
inline constexpr Color teal{128, 218, 210};

void panel(SDL_Renderer*, Rect, Color background = ink, Color edge = brass);
void keycap(SDL_Renderer*, TextRenderer&, Rect, std::string_view label);
void orb(SDL_Renderer*, float x, float y, bool filled);
void chevron(SDL_Renderer*, float x, float y);

}  // namespace vz::pixel_ui
