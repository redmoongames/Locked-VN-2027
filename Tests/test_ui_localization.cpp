#include <SDL3/SDL.h>

#include <cstdio>
#include <memory>
#include <string_view>

#include "Engine/app.h"
#include "Engine/assets.h"
#include "Engine/audio.h"
#include "Engine/localization.h"
#include "Engine/text.h"
#include "Exploration/exploration.h"

namespace {

using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

bool check(bool condition, const char* message) {
  if (!condition) std::fprintf(stderr, "%s\n", message);
  return condition;
}

bool equal(vz::Rect first, vz::Rect second) {
  return first.x == second.x && first.y == second.y && first.w == second.w && first.h == second.h;
}

bool font_pixels(vz::App& app, const vz::Assets& assets, vz::TextRenderer& text) {
  auto* font = text.body();
  auto* renderer = app.renderer();
  constexpr Uint32 hammerAndWrench = 0x1F6E0; // Noto Sans Symbols 2, outside Galmuri.
  const std::unique_ptr<TTF_Font, decltype(&TTF_CloseFont)> primary(
      TTF_OpenFont(assets.path("Fonts/Galmuri11.ttf").c_str(), 12), TTF_CloseFont);
  if (!check(primary && !TTF_FontHasGlyph(primary.get(), hammerAndWrench) &&
             TTF_FontHasGlyph(font, hammerAndWrench), "Symbol fallback is missing")) return false;
  const auto replacement = TTF_FontHasGlyph(font, 0xFFFD) ? "A�B" : "A?B";
  if (!check(text.measure(font, "A\xF4\x8F\xBF\xBF" "B") == text.measure(font, replacement) &&
             text.measure(font, std::string_view("A\0B", 3)) == text.measure(font, replacement),
             "Unknown or invalid characters must keep the surrounding text readable")) return false;

  const auto measured = text.layout(font, "Außerdem Übertragungswiederherstellung\nХоши", 65);
  if (!check(measured.lines.size() > 3 && measured.width <= 65 && measured.lines.back() == "Хоши",
             "Wrapping must keep UTF-8 characters and explicit breaks")) return false;

  app.begin_frame();
  text.draw_line(renderer, font, "Хоши · Cœur", 4.4f, 4.4f, {255, 255, 255});
  text.draw_line(renderer, font, "🛠", 4, 25, {255, 255, 255});
  text.draw_line(renderer, font, "Хоши · Cœur", 4, 45, {255, 0, 0});
  Surface surface(SDL_RenderReadPixels(renderer, nullptr), SDL_DestroySurface);
  if (!surface) return false;

  int white = 0, fallback = 0, red = 0;
  for (int y = 0; y < 64; ++y) {
    for (int x = 0; x < 128; ++x) {
      SDL_Color pixel{};
      if (!SDL_ReadSurfacePixel(surface.get(), x, y, &pixel.r, &pixel.g, &pixel.b, &pixel.a)) return false;
      if (y < 23) {
        if (!check(pixel.r == 0 || pixel.r == 255, "Pixel font has partial coverage")) return false;
        white += pixel.r == 255 && pixel.g == 255;
      } else if (y < 43) {
        fallback += pixel.r != 0;
      } else {
        red += pixel.r == 255 && pixel.g == 0;
      }
    }
  }
  return check(white > 0 && fallback > 0 && white == red,
               "Primary glyphs, fallback symbol or text color was rendered incorrectly");
}

void push_key(SDL_Keycode code) {
  SDL_Event event{};
  event.type = SDL_EVENT_KEY_DOWN;
  event.key.key = code;
  SDL_PushEvent(&event);
}

void push_click(float x, float y) {
  SDL_Event event{};
  event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
  event.button.button = SDL_BUTTON_LEFT;
  event.button.x = x;
  event.button.y = y;
  SDL_PushEvent(&event);
}

bool language_menu(vz::App& app, const vz::Assets& assets, vz::Exploration& game, vz::Localization& locale) {
  const auto tick = [&] {
    app.pump();
    game.update(0.f);
  };
  push_key(SDLK_F10);
  tick();
  push_key(SDLK_DOWN);
  tick();
  push_key(SDLK_RETURN);
  tick();
  if (!check(vz::languages[locale.selected()].code == "en" && locale.get("Language") == "Language",
             "Keyboard language selection or English source text failed")) return false;

  // A non-multiple window leaves letterboxing around the integer-scaled scene.
  SDL_SetWindowSize(app.window(), 1113, 659);
  SDL_SyncWindow(app.window());
  int w, h, px, py;
  if (!SDL_GetWindowSize(app.window(), &w, &h) ||
      !SDL_GetRenderOutputSize(app.renderer(), &px, &py)) return false;
  const auto viewport = vz::pixel_viewport(px, py, 480, 270);
  const auto click = [&](int x, int y) {
    push_click((viewport.x + x * viewport.w / 480) * w / px,
               (viewport.y + y * viewport.h / 270) * h / py);
    tick();
  };
  click(450, 13);
  click(220, 165);
  vz::Localization restored(assets, {});
  return check(restored.get("Language") == "Langue", "Mouse selection or saving language failed") &&
         check(locale.format("Level {0} · {1}", {"7", "Citerne"}) == "Niveau 7 · Citerne",
               "Translated format did not substitute arguments") &&
         check(restored.get("Uncatalogued phrase") == "Uncatalogued phrase",
               "Missing translation did not fall back to the English source");
}

}  // namespace

int main() {
  using namespace vz;
  if (!check(equal(pixel_viewport(1113, 659, 480, 270), {76, 59, 960, 540}) &&
             equal(pixel_viewport(2880, 1620, 480, 270), {0, 0, 2880, 1620}) &&
             equal(pixel_viewport(360, 240, 480, 270), {0, 18, 360, 203}),
             "Unexpected viewport for a letterboxed, high-density or small display")) return 1;

  App app;
  if (!app.init("UI localization test", 480, 270, true)) return 1;
  Assets assets;
  TextRenderer text;
  if (!assets.init(app.renderer()) || !text.init(assets) || !font_pixels(app, assets, text)) return 1;
  Localization locale(assets, "ru");
  if (!check(locale.get("Language") == "Язык" && locale.get("Max’s journal") == "Дневник Макса",
             "Russian interface or campaign strings are missing")) return 1;
  Audio audio;
  Exploration game(app, assets, text, audio, locale, "Locked — The Courtyard House", 480, 270);
  return game.init("start", MansionLayout::Courtyard) && language_menu(app, assets, game, locale) ? 0 : 1;
}
