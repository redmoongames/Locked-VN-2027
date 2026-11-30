#include "engine/app.h"

#include <algorithm>
#include <cmath>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "engine/core.h"

namespace vz {

App::~App() { shutdown(); }

bool App::init(const std::string& title, bool hidden) {
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    log_warn("SDL_Init failed: %s", SDL_GetError());
    return false;
  }
  SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
  if (hidden) flags |= SDL_WINDOW_HIDDEN;
  window_ = SDL_CreateWindow(title.c_str(), winW_, winH_, flags);
  if (!window_) {
    log_warn("SDL_CreateWindow failed: %s", SDL_GetError());
    return false;
  }
  renderer_ = SDL_CreateRenderer(window_, nullptr);
  if (!renderer_) {
    log_warn("SDL_CreateRenderer failed: %s", SDL_GetError());
    return false;
  }
  SDL_SetRenderVSync(renderer_, 1);
  target_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET,
                              static_cast<int>(kVirtualWidth), static_cast<int>(kVirtualHeight));
  if (!target_) {
    log_warn("render target failed: %s", SDL_GetError());
    return false;
  }
  SDL_SetTextureBlendMode(target_, SDL_BLENDMODE_BLEND);
  return true;
}

void App::shutdown() {
  if (target_) SDL_DestroyTexture(target_);
  target_ = nullptr;
  if (renderer_) SDL_DestroyRenderer(renderer_);
  renderer_ = nullptr;
  if (window_) SDL_DestroyWindow(window_);
  window_ = nullptr;
  SDL_Quit();
}

Rect App::viewport() const {
  int pw = 0, ph = 0;
  SDL_GetWindowSizeInPixels(window_, &pw, &ph);
  if (pw <= 0 || ph <= 0) return {0, 0, kVirtualWidth, kVirtualHeight};
  if (pixelPerfect_) {
    const int s = std::max(1, std::min(pw / nativeW_, ph / nativeH_));
    const int w = nativeW_ * s, h = nativeH_ * s;
    return {float((pw-w)/2), float((ph-h)/2), float(w), float(h)};
  }
  const float scale = std::min(static_cast<float>(pw) / kVirtualWidth,
                               static_cast<float>(ph) / kVirtualHeight);
  const float w = kVirtualWidth * scale;
  const float h = kVirtualHeight * scale;
  return {(static_cast<float>(pw) - w) * 0.5f, (static_cast<float>(ph) - h) * 0.5f, w, h};
}

void App::map_mouse(float wx, float wy, float* vx, float* vy) const {
  int ww = 0, wh = 0, pw = 0, ph = 0;
  SDL_GetWindowSize(window_, &ww, &wh);
  SDL_GetWindowSizeInPixels(window_, &pw, &ph);
  const float sx = ww > 0 ? static_cast<float>(pw) / static_cast<float>(ww) : 1.0f;
  const float sy = wh > 0 ? static_cast<float>(ph) / static_cast<float>(wh) : 1.0f;
  const Rect vp = viewport();
  *vx = (wx * sx - vp.x) / vp.w * kVirtualWidth;
  *vy = (wy * sy - vp.y) / vp.h * kVirtualHeight;
}

void App::set_pixel_perfect(bool enabled, int nativeW, int nativeH) {
  pixelPerfect_ = enabled;
  nativeW_ = std::max(1, nativeW); nativeH_ = std::max(1, nativeH);
  SDL_SetTextureScaleMode(target_, enabled ? SDL_SCALEMODE_NEAREST : SDL_SCALEMODE_LINEAR);
  SDL_SetWindowMinimumSize(window_, enabled ? nativeW_ : 1, enabled ? nativeH_ : 1);
}

void App::toggle_fullscreen() {
  fullscreen_ = !fullscreen_;
  SDL_SetWindowFullscreen(window_, fullscreen_);
}

namespace {
App::Key translate(SDL_Keycode code) {
  switch (code) {
    case SDLK_ESCAPE: return App::Key::Escape;
    case SDLK_SPACE: return App::Key::Space;
    case SDLK_RETURN:
    case SDLK_KP_ENTER: return App::Key::Enter;
    case SDLK_UP: return App::Key::Up;
    case SDLK_DOWN: return App::Key::Down;
    case SDLK_LEFT: return App::Key::Left;
    case SDLK_RIGHT: return App::Key::Right;
    case SDLK_F5: return App::Key::F5;
    case SDLK_F11: return App::Key::F11;
    case SDLK_S: return App::Key::S;
    case SDLK_L: return App::Key::L;
    default: return App::Key::None;
  }
}
}  // namespace

void App::pump() {
  frame_ = Frame{};
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    switch (e.type) {
      case SDL_EVENT_QUIT:
        frame_.quit = true;
        break;
      case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (e.button.button == SDL_BUTTON_LEFT) {
          frame_.click = true;
        } else if (e.button.button == SDL_BUTTON_RIGHT) {
          frame_.rightClick = true;
        }
        map_mouse(e.button.x, e.button.y, &frame_.mouseX, &frame_.mouseY);
        break;
      case SDL_EVENT_MOUSE_MOTION:
        map_mouse(e.motion.x, e.motion.y, &frame_.mouseX, &frame_.mouseY);
        break;
      case SDL_EVENT_MOUSE_WHEEL:
        frame_.wheel += static_cast<int>(e.wheel.y);
        break;
      case SDL_EVENT_KEY_DOWN:
        if (e.key.repeat) break;
        frame_.key = translate(e.key.key);
        frame_.ctrl = (e.key.mod & SDL_KMOD_CTRL) != 0;
        if (e.key.key == SDLK_F11) toggle_fullscreen();
        break;
      default:
        break;
    }
  }
  // Keep the cursor position available on frames without a mouse event too.
  float mouseX=0, mouseY=0;
  SDL_GetMouseState(&mouseX,&mouseY);
  map_mouse(mouseX,mouseY,&frame_.mouseX,&frame_.mouseY);
}

void App::begin_frame() {
  SDL_SetRenderTarget(renderer_, target_);
  SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
  SDL_RenderClear(renderer_);
}

void App::end_frame() {
  SDL_SetRenderTarget(renderer_, nullptr);
  SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
  SDL_RenderClear(renderer_);
  const Rect vp = viewport();
  const SDL_FRect dst{vp.x, vp.y, vp.w, vp.h};
  SDL_RenderTexture(renderer_, target_, nullptr, &dst);
  SDL_RenderPresent(renderer_);
}


bool App::screenshot(const std::string& path) {
  SDL_SetRenderTarget(renderer_, target_);
  SDL_Surface* surf = SDL_RenderReadPixels(renderer_, nullptr);
  if (!surf) {
    log_warn("SDL_RenderReadPixels failed: %s", SDL_GetError());
    return false;
  }
  SDL_Surface* rgba = SDL_ConvertSurface(surf, SDL_PIXELFORMAT_RGBA32);
  SDL_DestroySurface(surf);
  if (!rgba) return false;
  const bool ok = stbi_write_png(path.c_str(), rgba->w, rgba->h, 4, rgba->pixels, rgba->pitch) != 0;
  SDL_DestroySurface(rgba);
  return ok;
}

}  // namespace vz
