#include "Engine/text.h"

#include <algorithm>
#include <cmath>

#include "Engine/assets.h"

namespace vz {

TextRenderer::~TextRenderer() {
  for (auto& [key, entry] : cache_) SDL_DestroyTexture(entry.tex);
  for (const auto& face : fonts_) {
    if (face.primary) TTF_CloseFont(face.primary);
    if (face.fallback) TTF_CloseFont(face.fallback);
    if (face.symbols) TTF_CloseFont(face.symbols);
  }
  if (initialized_) TTF_Quit();
}

bool TextRenderer::init(const Assets& assets) {
  initialized_ = TTF_Init();
  if (!initialized_) {
    log_warn("TTF_Init failed: %s", SDL_GetError());
    return false;
  }

  constexpr std::array sizes{10, 12, 24, 38};
  constexpr std::array primaryPaths{"Fonts/Galmuri9.ttf", "Fonts/Galmuri11.ttf",
                                    "Fonts/Montserrat-Regular.ttf", "Fonts/Montserrat-Regular.ttf"};
  for (std::size_t i = 0; i < fonts_.size(); ++i) {
    auto& face = fonts_[i];
    const int size = sizes[i];
    const auto open = [&](std::string_view file) {
      auto* font = TTF_OpenFont(assets.path(file).c_str(), float(size));
      if (!font) log_warn("Cannot open font %.*s: %s", int(file.size()), file.data(), SDL_GetError());
      return font;
    };
    face.primary = open(primaryPaths[i]);
    if (i < 2) face.fallback = open("Fonts/Montserrat-Regular.ttf");
    else if (!face.primary) face.primary = open("Fonts/Galmuri11.ttf");
    face.symbols = open("Fonts/NotoSansSymbols2-Regular.ttf");
    const bool pixel = i < 2 && face.primary != nullptr;
    if (!face.primary) {
      face.primary = face.fallback;
      face.fallback = nullptr;
    }
    if (!face.primary) return false;

    TTF_SetFontHinting(face.primary, pixel ? TTF_HINTING_MONO : TTF_HINTING_LIGHT);
    for (auto* fallback : {face.fallback, face.symbols}) {
      if (fallback && !TTF_AddFallbackFont(face.primary, fallback))
        log_warn("Cannot attach fallback font: %s", SDL_GetError());
    }
  }
  return true;
}

std::string_view TextRenderer::prepare(TTF_Font* font, std::string_view text, std::string& replaced) const {
  const char* cursor = text.data();
  auto remaining = text.size();
  std::size_t unchanged = 0;
  while (remaining) {
    const auto start = text.size() - remaining;
    const Uint32 codepoint = SDL_StepUTF8(&cursor, &remaining);
    if (codepoint == 0) {
      // SDL stops at a NUL even when a byte count was supplied.
      ++cursor;
      --remaining;
    }
    const auto consumed = text.size() - remaining - start;
    const bool malformed = codepoint == SDL_INVALID_UNICODE_CODEPOINT && consumed == 1;
    if (codepoint && !malformed && TTF_FontHasGlyph(font, codepoint)) continue;
    if (missing_.insert(codepoint).second) log_warn("Missing glyph U+%04X", unsigned(codepoint));
    replaced += text.substr(unchanged, start - unchanged);
    replaced += TTF_FontHasGlyph(font, 0xFFFD) ? "�" : "?";
    unchanged = text.size() - remaining;
  }
  if (unchanged == 0) return text;
  replaced += text.substr(unchanged);
  return replaced;
}

float TextRenderer::measure(TTF_Font* font, std::string_view text) const {
  if (!font || text.empty()) return 0.f;
  std::string replaced;
  text = prepare(font, text, replaced);
  int width = 0;
  TTF_GetStringSize(font, text.data(), text.size(), &width, nullptr);
  return float(width);
}

TextLayout TextRenderer::layout(TTF_Font* font, std::string_view text, float maxWidth) const {
  TextLayout out;
  if (!font) return out;
  const auto append = [&](std::string_view line) {
    out.width = std::max(out.width, measure(font, line));
    out.lines.emplace_back(line);
  };
  while (true) {
    const auto end = text.find('\n');
    auto line = utf8_trim(text.substr(0, end));
    while (measure(font, line) > maxWidth) {
      std::size_t fits = 0;
      std::size_t space = 0;
      for (std::size_t length = 0; length < line.size();) {
        if (line[length] == ' ' && length) space = length;
        length += utf8_offset(line.substr(length), 1);
        if (measure(font, line.substr(0, length)) > maxWidth) break;
        fits = length;
      }
      const auto cut = space ? space : std::max(fits, utf8_offset(line, 1));
      append(line.substr(0, cut));
      line = utf8_trim(line.substr(cut));
    }
    append(line);
    if (end == std::string_view::npos) break;
    text.remove_prefix(end + 1);
  }
  return out;
}

void TextRenderer::draw_line(SDL_Renderer* renderer, TTF_Font* font, std::string_view text,
                             float x, float y, Color color, int scale) {
  if (!font || text.empty()) return;
  const auto key = std::to_string(reinterpret_cast<std::uintptr_t>(font)) + "|" + std::string(text);
  auto it = cache_.find(key);
  if (it == cache_.end()) {
    if (cache_.size() >= 256) {
      for (auto& [oldKey, entry] : cache_) SDL_DestroyTexture(entry.tex);
      cache_.clear();
    }
    std::string replaced;
    text = prepare(font, text, replaced);
    constexpr SDL_Color white{255, 255, 255, 255};
    SDL_Surface* surface = TTF_RenderText_Blended(font, text.data(), text.size(), white);
    if (!surface) return;
    Cached entry{SDL_CreateTextureFromSurface(renderer, surface), float(surface->w), float(surface->h)};
    SDL_DestroySurface(surface);
    if (!entry.tex) return;
    SDL_SetTextureBlendMode(entry.tex, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(entry.tex, SDL_SCALEMODE_NEAREST);
    it = cache_.emplace(key, entry).first;
  }
  const auto& entry = it->second;
  SDL_SetTextureColorMod(entry.tex, color.r, color.g, color.b);
  SDL_SetTextureAlphaMod(entry.tex, color.a);
  const SDL_FRect destination{std::round(x), std::round(y), entry.w * scale, entry.h * scale};
  SDL_RenderTexture(renderer, entry.tex, nullptr, &destination);
}

void TextRenderer::draw(SDL_Renderer* renderer, TTF_Font* font, const TextLayout& layout,
                        float x, float y, float lineHeight, Color color) {
  for (std::size_t i = 0; i < layout.lines.size(); ++i)
    draw_line(renderer, font, layout.lines[i], x, y + float(i) * lineHeight, color);
}

}  // namespace vz
