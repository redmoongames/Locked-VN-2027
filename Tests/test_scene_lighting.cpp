#include "Exploration/scene_lighting.h"

#include <cmath>
#include <iostream>

namespace {

bool near_color(SDL_Surface* pixels, int x, int y, SDL_Color expected, int tolerance = 0) {
  SDL_Color actual{};
  if (!pixels || !SDL_ReadSurfacePixel(pixels, x, y, &actual.r, &actual.g, &actual.b, &actual.a))
    return false;
  const bool matches = std::abs(int(actual.r) - expected.r) <= tolerance &&
                       std::abs(int(actual.g) - expected.g) <= tolerance &&
                       std::abs(int(actual.b) - expected.b) <= tolerance && actual.a == expected.a;
  if (!matches)
    std::cerr << "Unexpected RGB at " << x << ',' << y << ": "
              << int(actual.r) << ',' << int(actual.g) << ',' << int(actual.b) << '\n';
  return matches;
}

}  // namespace

int main() {
  constexpr int width = 128, height = 96;
  using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
  Surface surface(SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
  if (!surface) return 1;
  const std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
      SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
  if (!renderer) return 1;
  auto* r = renderer.get();
  const std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> scene(
      SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, width, height), SDL_DestroyTexture);
  if (!scene || !SDL_SetRenderTarget(r, scene.get())) return 1;

  vz::SceneLighting lighting;
  const auto render = [&] {
    SDL_SetRenderDrawColor(r, 160, 120, 100, 255);
    if (SDL_RenderClear(r) && lighting.apply(r, width, height) && SDL_GetRenderTarget(r) == scene.get())
      return Surface(SDL_RenderReadPixels(r, nullptr), SDL_DestroySurface);
    return Surface(nullptr, SDL_DestroySurface);
  };
  constexpr SDL_Color black{0, 0, 0, 255};
  constexpr SDL_FPoint center{36.f, 48.f}, radius{58.f, 44.f};
  const auto dark = render();
  if (!near_color(dark.get(), 36, 48, black)) return 1;

  lighting.add_light({center, center, radius, {1.f, .5f, .25f, 1.f}, 2.f});
  const auto tinted = render();
  if (!near_color(tinted.get(), 36, 48, {160, 60, 25, 255}, 2) ||
      !near_color(tinted.get(), 110, 48, black)) return 1;

  lighting.add_light({center, center, radius, {0.f, 0.f, .5f, 1.f}, 2.f});
  const auto overlap = render();
  if (!near_color(overlap.get(), 36, 48, {160, 60, 75, 255}, 2)) return 1;

  const SDL_FRect wall{50.f, 15.f, 12.f, 70.f};
  lighting.add_occluder(wall);
  const auto shadowed = render();
  if (!near_color(shadowed.get(), 36, 48, {160, 60, 75, 255}, 6) ||
      !near_color(shadowed.get(), 67, 48, black)) return 1;
  Uint8 red = 0;
  if (!SDL_ReadSurfacePixel(overlap.get(), 67, 48, &red, nullptr, nullptr, nullptr) || red < 25) return 1;
  if (!near_color(shadowed.get(), 56, 48, black)) return 1;
  lighting.add_wall_receiver({wall, {48.f, 15.f, 1.f, 70.f}, vz::WallSide::West, .9f, .55f});
  const auto visibleWall = render();
  if (!SDL_ReadSurfacePixel(visibleWall.get(), 56, 48, &red, nullptr, nullptr, nullptr) || red < 70 ||
      !near_color(visibleWall.get(), 67, 48, black)) return 1;

  lighting.clear();
  lighting.add_light({center, center, radius, {1.f, 1.f, 1.f, 1.f}, 0.f, vz::LightShape::Window});
  const auto window = render();
  if (!near_color(window.get(), 36, 24, black) ||
      !SDL_ReadSurfacePixel(window.get(), 46, 48, &red, nullptr, nullptr, nullptr) || red < 80) return 1;
  lighting.clear(24);
  constexpr SDL_FRect topWall{90.f, 0.f, 18.f, 18.f};
  constexpr SDL_FPoint offscreen{99.f, -6.f};
  lighting.add_occluder(topWall);
  lighting.add_wall_receiver({topWall, {90.f, -3.f, 18.f, 1.f}, vz::WallSide::North, .9f, .6f});
  lighting.add_light({offscreen, offscreen, {24.f, 40.f}, {1.f, 1.f, 1.f, 1.f}, 0.f});
  const auto cropped = render();
  if (!SDL_ReadSurfacePixel(cropped.get(), 99, 12, &red, nullptr, nullptr, nullptr) || red < 70 ||
      !near_color(cropped.get(), 99, 21, black)) return 1;

  const auto add_player_light = [&](vz::LightShape shape, SDL_Point direction = {1, 0}) {
    lighting.clear();
    const float range = 6.f * vz::player_light_zones(shape).farRadius;
    lighting.add_light({center, center, {range, range}, {1.f, 1.f, 1.f, 1.f}, 0.f, shape, direction});
  };
  add_player_light(vz::LightShape::Ordinary);
  const auto ordinary = render();
  if (!near_color(ordinary.get(), 36, 48, {45, 34, 28, 255}, 2) ||
      !near_color(ordinary.get(), 54, 48, {31, 23, 19, 255}, 2) ||
      !near_color(ordinary.get(), 72, 48, {7, 5, 4, 255}, 2) ||
      !near_color(ordinary.get(), 86, 48, black)) return 1;

  add_player_light(vz::LightShape::Lamp);
  const auto lamp = render();
  if (!near_color(lamp.get(), 36, 48, {160, 120, 100, 255}, 2) ||
      !near_color(lamp.get(), 54, 48, {134, 101, 84, 255}, 4) ||
      !near_color(lamp.get(), 72, 48, {62, 47, 39, 255}, 4) ||
      !near_color(lamp.get(), 84, 48, {10, 7, 6, 255}, 3) ||
      !near_color(lamp.get(), 92, 48, black)) return 1;

  add_player_light(vz::LightShape::Flashlight);
  const auto flashlight = render();
  if (!near_color(flashlight.get(), 36, 48, {37, 28, 23, 255}, 2) ||
      !near_color(flashlight.get(), 28, 48, {21, 16, 13, 255}, 3) ||
      !SDL_ReadSurfacePixel(flashlight.get(), 52, 48, &red, nullptr, nullptr, nullptr) || red < 100 ||
      !SDL_ReadSurfacePixel(flashlight.get(), 75, 48, &red, nullptr, nullptr, nullptr) || red < 90 ||
      !near_color(flashlight.get(), 36, 78, black) || !near_color(flashlight.get(), 5, 48, black) ||
      !near_color(flashlight.get(), 104, 48, black)) return 1;
  lighting.add_occluder(wall);
  const auto blockedBeam = render();
  if (!near_color(blockedBeam.get(), 75, 48, black)) return 1;

  add_player_light(vz::LightShape::Flashlight, {1, 1});
  const auto diagonal = render();
  if (!SDL_ReadSurfacePixel(diagonal.get(), 63, 75, &red, nullptr, nullptr, nullptr) || red < 90 ||
      !near_color(diagonal.get(), 75, 48, black)) return 1;
  SDL_SetRenderTarget(r, nullptr);
  return 0;
}
