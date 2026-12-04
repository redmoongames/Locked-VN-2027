#include "Engine/app.h"

#include <algorithm>
#include <cmath>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "Engine/core.h"

namespace vz {

App::~App() { shutdown(); }

bool App::init(const std::string& title, int width, int height, bool hidden) {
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
  nativeW_ = width;
  nativeH_ = height;
  target_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET,
                              nativeW_, nativeH_);
  hdTarget_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET,
                                hd_width, hd_height);
  overlay_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET,
                               hd_width, hd_height);
  if (!target_ || !hdTarget_ || !overlay_) {
    log_warn("render target failed: %s", SDL_GetError());
    return false;
  }
  SDL_SetTextureScaleMode(target_, SDL_SCALEMODE_NEAREST);
  SDL_SetTextureBlendMode(target_, SDL_BLENDMODE_NONE);
  SDL_SetTextureScaleMode(hdTarget_, SDL_SCALEMODE_LINEAR);
  SDL_SetTextureBlendMode(hdTarget_, SDL_BLENDMODE_NONE);
  SDL_SetTextureScaleMode(overlay_, SDL_SCALEMODE_LINEAR);
  if (!SDL_SetTextureBlendMode(overlay_, SDL_BLENDMODE_BLEND_PREMULTIPLIED)) {
    log_warn("Overlay blend mode failed: %s", SDL_GetError());
    return false;
  }
  SDL_SetWindowMinimumSize(window_, nativeW_, nativeH_);
  return true;
}

void App::shutdown() {
  if (overlay_) SDL_DestroyTexture(overlay_);
  overlay_ = nullptr;
  if (hdTarget_) SDL_DestroyTexture(hdTarget_);
  hdTarget_ = nullptr;
  if (target_) SDL_DestroyTexture(target_);
  target_ = nullptr;
  if (renderer_) SDL_DestroyRenderer(renderer_);
  renderer_ = nullptr;
  if (window_) SDL_DestroyWindow(window_);
  window_ = nullptr;
  SDL_Quit();
}

Rect App::viewport(Canvas canvas) const {
  int pw = 0, ph = 0;
  SDL_GetRenderOutputSize(renderer_, &pw, &ph);
  if (canvas == Canvas::Pixel) return pixel_viewport(pw, ph, nativeW_, nativeH_);
  if (pw <= 0 || ph <= 0) return {0, 0, hd_width, hd_height};
  const float scale = std::min(float(pw) / hd_width, float(ph) / hd_height);
  const int w = std::max(1, int(std::round(hd_width * scale)));
  const int h = std::max(1, int(std::round(hd_height * scale)));
  return {float((pw - w) / 2), float((ph - h) / 2), float(w), float(h)};
}

SDL_FPoint App::map_mouse(float wx, float wy, Canvas canvas) const {
  int ww = 0, wh = 0, pw = 0, ph = 0;
  SDL_GetWindowSize(window_, &ww, &wh);
  SDL_GetRenderOutputSize(renderer_, &pw, &ph);
  const float sx = ww > 0 && pw > 0 ? static_cast<float>(pw) / static_cast<float>(ww) : 1.0f;
  const float sy = wh > 0 && ph > 0 ? static_cast<float>(ph) / static_cast<float>(wh) : 1.0f;
  const Rect vp = viewport(canvas);
  const int w = canvas == Canvas::Pixel ? nativeW_ : hd_width;
  const int h = canvas == Canvas::Pixel ? nativeH_ : hd_height;
  return {(wx * sx - vp.x) / vp.w * w, (wy * sy - vp.y) / vp.h * h};
}

void App::toggle_fullscreen() {
  set_fullscreen(!fullscreen_);
}

bool App::set_fullscreen(bool enabled) {
  if (fullscreen_ == enabled) return true;
  if (!SDL_SetWindowFullscreen(window_, enabled)) return false;
  fullscreen_ = enabled;
  return true;
}

namespace {
App::Key translate(SDL_Keycode code) {
  switch (code) {
    case SDLK_ESCAPE: return App::Key::Escape;
    case SDLK_TAB: return App::Key::Tab;
    case SDLK_SPACE: return App::Key::Space;
    case SDLK_RETURN:
    case SDLK_KP_ENTER: return App::Key::Enter;
    case SDLK_UP: return App::Key::Up;
    case SDLK_DOWN: return App::Key::Down;
    case SDLK_LEFT: return App::Key::Left;
    case SDLK_RIGHT: return App::Key::Right;
    case SDLK_F5: return App::Key::F5;
    case SDLK_F10: return App::Key::F10;
    case SDLK_F11: return App::Key::F11;
    case SDLK_S: return App::Key::S;
    case SDLK_L: return App::Key::L;
    default: return App::Key::None;
  }
}
}  // namespace

void App::pump(const std::function<bool(const SDL_Event&)>& intercept) {
  frame_ = Frame{};
  const auto setMouse = [&](float x, float y) {
    const auto position = map_mouse(x, y, activeCanvas_);
    frame_.mouseX = position.x;
    frame_.mouseY = position.y;
  };
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    if (e.type != SDL_EVENT_QUIT && intercept && intercept(e)) continue;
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
        setMouse(e.button.x, e.button.y);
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
  if (!frame_.click && !frame_.rightClick) {
    float mouseX = 0, mouseY = 0;
    SDL_GetMouseState(&mouseX, &mouseY);
    setMouse(mouseX, mouseY);
  }
}

SDL_Texture* App::scene_target() const {
  return activeCanvas_ == Canvas::Pixel ? target_ : hdTarget_;
}

void App::begin_frame(Canvas canvas) {
  activeCanvas_ = canvas;
  overlayDrawn_ = false;
  SDL_SetRenderTarget(renderer_, scene_target());
  SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
  SDL_RenderClear(renderer_);
}

void App::begin_overlay() {
  overlayDrawn_ = true;
  SDL_SetRenderTarget(renderer_, overlay_);
  SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 0);
  SDL_RenderClear(renderer_);
}

void App::end_frame() {
  SDL_SetRenderTarget(renderer_, nullptr);
  SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
  SDL_RenderClear(renderer_);
  const auto composite = [&](SDL_Texture* texture, Canvas canvas) {
    const Rect vp = viewport(canvas);
    const SDL_FRect dst{vp.x, vp.y, vp.w, vp.h};
    SDL_RenderTexture(renderer_, texture, nullptr, &dst);
  };
  composite(scene_target(), activeCanvas_);
  if (overlayDrawn_) composite(overlay_, Canvas::HighDefinition);
  SDL_RenderPresent(renderer_);
}


bool App::screenshot(const std::string& path) {
  auto* previous = SDL_GetRenderTarget(renderer_);
  SDL_SetRenderTarget(renderer_, scene_target());
  SDL_Surface* surf = SDL_RenderReadPixels(renderer_, nullptr);
  SDL_SetRenderTarget(renderer_, previous);
  if (!surf) {
    log_warn("SDL_RenderReadPixels failed: %s", SDL_GetError());
    return false;
  }
  SDL_Surface* rgba = SDL_ConvertSurface(surf, SDL_PIXELFORMAT_RGBA32);
  SDL_DestroySurface(surf);
  if (!rgba) return false;
  // Keep the existing capture size, independent of the window and display density.
  SDL_Surface* capture = SDL_ScaleSurface(rgba, 1920, 1080, SDL_SCALEMODE_NEAREST);
  SDL_DestroySurface(rgba);
  if (!capture) return false;
  const bool ok = stbi_write_png(path.c_str(), capture->w, capture->h, 4, capture->pixels, capture->pitch) != 0;
  SDL_DestroySurface(capture);
  return ok;
}

}  // namespace vz
