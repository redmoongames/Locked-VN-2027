#pragma once

#include <SDL3/SDL.h>

#include <functional>
#include <string>

#include "Engine/core.h"

namespace vz {

// SDL window, native-resolution framebuffer and pointer mapping.
class App {
 public:
  enum class Canvas { Pixel, HighDefinition };
  static constexpr int hd_width = 1920;
  static constexpr int hd_height = 1080;

  enum class Key { None, Escape, Tab, Space, Enter, Up, Down, Left, Right, F5, F10, F11, S, L };

  struct Frame {
    bool quit = false;
    bool click = false;
    bool rightClick = false;
    float mouseX = 0.0f;
    float mouseY = 0.0f;
    Key key = Key::None;
    int wheel = 0;
    bool ctrl = false;
  };

  App() = default;
  ~App();
  App(const App&) = delete;
  App& operator=(const App&) = delete;

  bool init(const std::string& title, int width, int height, bool hidden = false);
  void shutdown();

  Frame& frame() { return frame_; }
  SDL_Renderer* renderer() const { return renderer_; }
  SDL_Window* window() const { return window_; }
  SDL_Texture* canvas() const { return target_; }

  void pump(const std::function<bool(const SDL_Event&)>& intercept = {});
  void begin_frame(Canvas canvas = Canvas::Pixel);
  void begin_overlay();
  void end_frame();
  SDL_FPoint map_mouse(float wx, float wy, Canvas canvas) const;
  bool screenshot(const std::string& path);
  void toggle_fullscreen();
  bool set_fullscreen(bool enabled);
  bool fullscreen() const { return fullscreen_; }

 private:
  Rect viewport(Canvas canvas) const;
  SDL_Texture* scene_target() const;

  SDL_Window* window_ = nullptr;
  SDL_Renderer* renderer_ = nullptr;
  SDL_Texture* target_ = nullptr;
  SDL_Texture* hdTarget_ = nullptr;
  SDL_Texture* overlay_ = nullptr;
  Canvas activeCanvas_ = Canvas::Pixel;
  bool overlayDrawn_ = false;
  Frame frame_;
  bool fullscreen_ = false;
  int nativeW_ = 480, nativeH_ = 270;
  int winW_ = 1440, winH_ = 810;
};

}  // namespace vz
