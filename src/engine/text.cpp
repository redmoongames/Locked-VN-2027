#include "engine/text.h"

#include <algorithm>

namespace vz {

namespace {
std::string key_for(TTF_Font* font, std::string_view text) {
  return std::to_string(reinterpret_cast<std::uintptr_t>(font)) + "|" + std::string(text);
}
}  // namespace

TextRenderer::~TextRenderer() {
  for (auto* fonts : {&regular_, &black_, &pixelRegular_, &pixelBlack_}) {
    for (auto& e : *fonts) TTF_CloseFont(e.second);
  }
  for (auto& e : cache_) {
    if (e.second.tex) SDL_DestroyTexture(e.second.tex);
  }
}

bool TextRenderer::init(const std::string& regular, const std::string& black) {
  pathRegular_ = regular;
  pathBlack_ = black;
  if (!TTF_Init()) {
    log_warn("TTF_Init failed: %s", SDL_GetError());
    return false;
  }
  return true;
}

TTF_Font* TextRenderer::font_at(std::unordered_map<int, TTF_Font*>& fonts, const std::string& path,
                                int size, bool pixel) {
  auto it = fonts.find(size);
  if (it != fonts.end()) return it->second;
  TTF_Font* font = TTF_OpenFont(path.c_str(), static_cast<float>(size));
  if (!font) {
    log_warn("font not found: %s (%s)", path.c_str(), SDL_GetError());
  } else {
    TTF_SetFontHinting(font, pixel ? TTF_HINTING_MONO : TTF_HINTING_LIGHT);
  }
  fonts[size] = font;
  return font;
}

TTF_Font* TextRenderer::regular(int size, bool pixel) {
  return font_at(pixel ? pixelRegular_ : regular_, pathRegular_, size, pixel);
}

TTF_Font* TextRenderer::black(int size, bool pixel) {
  return font_at(pixel ? pixelBlack_ : black_, pathBlack_, size, pixel);
}

float TextRenderer::measure(TTF_Font* font, std::string_view text) const {
  if (!font || text.empty()) return 0.0f;
  int w = 0, h = 0;
  if (!TTF_GetStringSize(font, text.data(), text.size(), &w, &h)) return 0.0f;
  return static_cast<float>(w);
}

TextLayout TextRenderer::layout(TTF_Font* font, std::string_view text, float maxWidth) {
  TextLayout out;
  if (!font) return out;

  std::string current;
  float currentWidth = 0.0f;

  auto flush = [&]() {
    if (!current.empty()) {
      out.width = std::max(out.width, currentWidth);
      out.lines.push_back(current);
      current.clear();
      currentWidth = 0.0f;
    }
  };

  auto push_word = [&](std::string_view word, bool spaceBefore) {
    const float w = measure(font, word);
    const float space = spaceBefore ? measure(font, " ") : 0.0f;
    if (currentWidth + w + space > maxWidth && !current.empty()) {
      flush();
      current.assign(word);
      currentWidth = w;
      return;
    }
    if (spaceBefore && !current.empty()) {
      current.push_back(' ');
      currentWidth += space;
    }
    current.append(word);
    currentWidth += w;
  };

  std::size_t i = 0;
  while (i <= text.size()) {
    const std::size_t start = i;
    while (i < text.size() && text[i] != ' ' && text[i] != '\n') {
      // skip continuation bytes naturally
      ++i;
      while (i < text.size() && (static_cast<unsigned char>(text[i]) & 0xC0) == 0x80) ++i;
    }
    const std::string_view word = text.substr(start, i - start);
    const bool spaceBefore = start > 0 && text[start - 1] == ' ';
    if (!word.empty()) push_word(word, spaceBefore);
    if (i < text.size()) {
      if (text[i] == '\n') {
        flush();
      }
      ++i;
    } else {
      break;
    }
  }
  flush();
  return out;
}

void TextRenderer::draw_line(SDL_Renderer* r, TTF_Font* font, std::string_view text, float x,
                             float y, Color color) {
  if (!font || text.empty()) return;
  const std::string key = key_for(font, text);
  auto it = cache_.find(key);
  if (it == cache_.end()) {
    if (cache_.size() > 256) {
      for (auto& e : cache_) {
        if (e.second.tex) SDL_DestroyTexture(e.second.tex);
      }
      cache_.clear();
    }
    SDL_Color c{color.r, color.g, color.b, color.a};
    SDL_Surface* surf = TTF_GetFontHinting(font) == TTF_HINTING_MONO
        ? TTF_RenderText_Solid(font, text.data(), text.size(), c)
        : TTF_RenderText_Blended(font, text.data(), text.size(), c);
    if (!surf) return;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(r, surf);
    Cached cached;
    cached.w = static_cast<float>(surf->w);
    cached.h = static_cast<float>(surf->h);
    cached.tex = tex;
    SDL_DestroySurface(surf);
    if (!tex) return;
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    it = cache_.emplace(key, cached).first;
  }
  if (!it->second.tex) return;
  const SDL_FRect dst{x, y, it->second.w, it->second.h};
  SDL_RenderTexture(r, it->second.tex, nullptr, &dst);
}

void TextRenderer::draw(SDL_Renderer* r, TTF_Font* font, const TextLayout& l, float x, float y,
                        float lineHeight, Color color, int visible) {
  if (!font) return;
  int remaining = visible;
  for (std::size_t i = 0; i < l.lines.size(); ++i) {
    const std::string& line = l.lines[i];
    const float ly = y + static_cast<float>(i) * lineHeight;
    if (visible < 0) {
      draw_line(r, font, line, x, ly, color);
      continue;
    }
    if (remaining <= 0) break;
    const std::size_t count = utf8_length(line);
    if (static_cast<std::size_t>(remaining) >= count) {
      draw_line(r, font, line, x, ly, color);
      remaining -= static_cast<int>(count);
    } else {
      const std::size_t cut = utf8_offset(line, static_cast<std::size_t>(remaining));
      draw_line(r, font, std::string_view(line).substr(0, cut), x, ly, color);
      remaining = 0;
    }
  }
}

}  // namespace vz
