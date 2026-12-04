#pragma once

#include <SDL3/SDL.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

namespace vz::location_paths {

inline std::filesystem::path from_utf8(std::string_view text) {
  return std::filesystem::path(std::u8string(text.begin(), text.end()));
}

inline std::string utf8(const std::filesystem::path& path) {
  const auto text = path.generic_u8string();
  return {text.begin(), text.end()};
}

inline std::filesystem::path configured_assets() {
  const char* base = SDL_GetBasePath();
  if (!base) return {};
  auto directory = from_utf8(base);
  if (!directory.has_filename()) directory = directory.parent_path();
#ifdef __APPLE__
  if (directory.filename() == "Resources" && directory.parent_path().filename() == "Contents"
      && directory.parent_path().parent_path().extension() == ".app")
    directory = directory.parent_path().parent_path().parent_path();
#endif
  std::ifstream config(directory / "location-assets.txt", std::ios::binary);
  std::string line;
  if (!std::getline(config, line)) return {};
  if (!line.empty() && line.back() == '\r') line.pop_back();
  if (line.starts_with("\xef\xbb\xbf")) line.erase(0, 3);
  return line.empty() ? std::filesystem::path{} : (directory / from_utf8(line)).lexically_normal();
}

} // namespace vz::location_paths
