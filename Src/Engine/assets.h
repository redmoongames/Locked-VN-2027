#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <string_view>
#include <unordered_map>

namespace vz {

// Locates the game data directory and caches GPU textures loaded from disk.
class Assets {
 public:
  Assets() = default;
  ~Assets();
  Assets(const Assets&) = delete;
  Assets& operator=(const Assets&) = delete;

  bool init(SDL_Renderer* renderer, std::string overrideRoot = {});
  const std::string& root() const { return root_; }

  std::string path(std::string_view rel) const;
  bool exists(std::string_view rel) const;
  bool read_text(std::string_view rel, std::string& out) const;

  // Returns nullptr and logs once when a texture is missing.
  SDL_Texture* texture(std::string_view rel);
  SDL_Texture* texture_remapped(std::string_view rel, std::string_view paletteRel);
  SDL_Texture* texture_any(std::string_view relNoExt0, std::string_view relNoExt1 = {});
  bool has_texture(std::string_view rel);

 private:
  SDL_Texture* load(std::string_view rel);
  SDL_Renderer* renderer_ = nullptr;
  std::string root_;
  std::unordered_map<std::string, SDL_Texture*> cache_;
  std::unordered_map<std::string, bool> misses_;
};

}  // namespace vz
