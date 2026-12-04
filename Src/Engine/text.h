#pragma once

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <array>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "Engine/core.h"

namespace vz {

class Assets;

struct TextLayout {
  std::vector<std::string> lines;
  float width = 0.0f;
};

class TextRenderer {
 public:
  TextRenderer() = default;
  ~TextRenderer();
  TextRenderer(const TextRenderer&) = delete;
  TextRenderer& operator=(const TextRenderer&) = delete;

  bool init(const Assets&);
  TTF_Font* small() const { return fonts_[0].primary; }
  TTF_Font* body() const { return fonts_[1].primary; }
  TTF_Font* console() const { return fonts_[2].primary; }
  TTF_Font* novel() const { return fonts_[3].primary; }

  float measure(TTF_Font* font, std::string_view text) const;
  TextLayout layout(TTF_Font* font, std::string_view text, float maxWidth) const;
  void draw(SDL_Renderer*, TTF_Font*, const TextLayout&, float x, float y, float lineHeight, Color);
  void draw_line(SDL_Renderer*, TTF_Font*, std::string_view, float x, float y, Color, int scale = 1);

 private:
  struct Face {
    TTF_Font* primary = nullptr;
    TTF_Font* fallback = nullptr;
    TTF_Font* symbols = nullptr;
  };
  struct Cached {
    SDL_Texture* tex = nullptr;
    float w = 0, h = 0;
  };
  std::string_view prepare(TTF_Font*, std::string_view, std::string& replaced) const;
  std::array<Face, 4> fonts_{};
  std::unordered_map<std::string, Cached> cache_;
  mutable std::unordered_set<Uint32> missing_;
  bool initialized_ = false;
};

}  // namespace vz
