#include "engine/core.h"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace vz {

Rect pixel_viewport(int outputW, int outputH, int canvasW, int canvasH) {
  if (outputW <= 0 || outputH <= 0) return {0, 0, float(canvasW), float(canvasH)};
  const float fit = std::min(float(outputW) / canvasW, float(outputH) / canvasH);
  const float scale = fit >= 1 ? std::floor(fit) : fit;
  const int w = std::max(1, int(std::round(canvasW * scale)));
  const int h = std::max(1, int(std::round(canvasH * scale)));
  return {float((outputW - w) / 2), float((outputH - h) / 2), float(w), float(h)};
}

void log_info(const char* fmt, ...) {
  std::va_list args;
  va_start(args, fmt);
  std::fputs("[vz] ", stdout);
  std::vfprintf(stdout, fmt, args);
  std::fputc('\n', stdout);
  va_end(args);
}

void log_warn(const char* fmt, ...) {
  std::va_list args;
  va_start(args, fmt);
  std::fputs("[vz][warn] ", stderr);
  std::vfprintf(stderr, fmt, args);
  std::fputc('\n', stderr);
  va_end(args);
}

std::size_t utf8_length(std::string_view s) {
  std::size_t n = 0;
  for (std::size_t i = 0; i < s.size(); ++i) {
    const auto c = static_cast<unsigned char>(s[i]);
    if ((c & 0xC0) != 0x80) ++n;
  }
  return n;
}

std::size_t utf8_offset(std::string_view s, std::size_t codepoints) {
  std::size_t seen = 0;
  std::size_t i = 0;
  while (i < s.size() && seen < codepoints) {
    ++i;
    while (i < s.size() && (static_cast<unsigned char>(s[i]) & 0xC0) == 0x80) ++i;
    ++seen;
  }
  return i;
}

std::string_view utf8_trim(std::string_view s) {
  auto ws = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
  while (!s.empty() && ws(s.front())) s.remove_prefix(1);
  while (!s.empty() && ws(s.back())) s.remove_suffix(1);
  return s;
}

std::string to_lower(std::string_view s) {
  std::string out(s);
  std::transform(out.begin(), out.end(), out.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return out;
}

}  // namespace vz
