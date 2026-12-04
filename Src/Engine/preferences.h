#pragma once

#include <SDL3/SDL.h>

#include <memory>
#include <string>
#include <string_view>

namespace vz::preferences {

inline std::string path(std::string_view filename) {
  const std::unique_ptr<char, decltype(&SDL_free)> directory(SDL_GetPrefPath("Locked", "Mansion"), SDL_free);
  return directory ? std::string(directory.get()) + std::string(filename) : std::string{};
}

inline bool write(const std::string& path, std::string_view text) {
  if (path.empty()) return false;
  const auto temporary = path + "." + std::to_string(SDL_GetPerformanceCounter()) + ".tmp";
  if (SDL_SaveFile(temporary.c_str(), text.data(), text.size()) &&
      SDL_RenamePath(temporary.c_str(), path.c_str())) return true;
  SDL_RemovePath(temporary.c_str());
  return false;
}

}  // namespace vz::preferences
