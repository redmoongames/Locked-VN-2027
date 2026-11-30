#pragma once

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "engine/core.h"

namespace vz {

struct TextLayout {
  std::vector<std::string> lines;
  float width = 0.0f;
};

// Owns TTF fonts at several sizes and draws wrapped, typewriter-friendly text.
class TextRenderer {
 public:
  TextRenderer() = default;
  ~TextRenderer();
  TextRenderer(const TextRenderer&) = delete;
  TextRenderer& operator=(const TextRenderer&) = delete;

  bool init(const std::string& regular, const std::string& black);
  TTF_Font* regular(int size, bool pixel = false);
  TTF_Font* black(int size, bool pixel = false);

  float measure(TTF_Font* font, std::string_view text) const;
  TextLayout layout(TTF_Font* font, std::string_view text, float maxWidth);
  // visible < 0 draws everything, otherwise only that many UTF-8 codepoints.
  void draw(SDL_Renderer* r, TTF_Font* font, const TextLayout& layout, float x, float y,
            float lineHeight, Color color, int visible = -1);
  void draw_line(SDL_Renderer* r, TTF_Font* font, std::string_view text, float x, float y,
                 Color color);

 private:
  TTF_Font* font_at(std::unordered_map<int, TTF_Font*>& fonts, const std::string& path, int size,
                    bool pixel);
  std::string pathRegular_, pathBlack_;
  std::unordered_map<int, TTF_Font*> regular_;
  std::unordered_map<int, TTF_Font*> black_;
  std::unordered_map<int, TTF_Font*> pixelRegular_;
  std::unordered_map<int, TTF_Font*> pixelBlack_;
  struct Cached {
    SDL_Texture* tex = nullptr;
    float w = 0, h = 0;
  };
  std::unordered_map<std::string, Cached> cache_;
};

}  // namespace vz
