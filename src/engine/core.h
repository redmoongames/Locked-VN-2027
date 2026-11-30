#pragma once

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

namespace vz {

struct Color {
  std::uint8_t r = 255, g = 255, b = 255, a = 255;
  constexpr Color() = default;
  constexpr Color(std::uint8_t rr, std::uint8_t gg, std::uint8_t bb, std::uint8_t aa = 255)
      : r(rr), g(gg), b(bb), a(aa) {}
  static constexpr Color rgb(int rr, int gg, int bb, int aa = 255) {
    return Color(static_cast<std::uint8_t>(rr), static_cast<std::uint8_t>(gg),
                 static_cast<std::uint8_t>(bb), static_cast<std::uint8_t>(aa));
  }
};

struct Rect {
  float x = 0, y = 0, w = 0, h = 0;
  constexpr Rect() = default;
  constexpr Rect(float xx, float yy, float ww, float hh) : x(xx), y(yy), w(ww), h(hh) {}
  constexpr bool contains(float px, float py) const {
    return px >= x && py >= y && px < x + w && py < y + h;
  }
};

constexpr float kVirtualWidth = 1920.0f;
constexpr float kVirtualHeight = 1080.0f;

void log_info(const char* fmt, ...);
void log_warn(const char* fmt, ...);

// UTF-8 helpers. Indices are byte offsets.
std::size_t utf8_length(std::string_view s);
std::size_t utf8_offset(std::string_view s, std::size_t codepoints);
std::string_view utf8_trim(std::string_view s);
std::string to_lower(std::string_view s);

}  // namespace vz
