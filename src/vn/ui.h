#pragma once

#include <SDL3/SDL.h>

#include <string>

#include "engine/core.h"
#include "engine/text.h"

namespace vz::ui {

void fill(SDL_Renderer* r, Rect rect, Color color);
void border(SDL_Renderer* r, Rect rect, Color color, float thickness = 2.0f);
void button(SDL_Renderer* r, TextRenderer& text, Rect rect, const std::string& label, bool hovered,
            bool enabled, bool focused, int fontSize = 34);
void text_center(SDL_Renderer* r, TextRenderer& text, TTF_Font* font, const std::string& str,
                 Rect rect, Color color, float lineHeight);
void text_left(SDL_Renderer* r, TextRenderer& text, TTF_Font* font, const std::string& str,
               float x, float y, Color color);
void text_right(SDL_Renderer* r, TextRenderer& text, TTF_Font* font, const std::string& str,
                float right, float y, Color color);

}  // namespace vz::ui
