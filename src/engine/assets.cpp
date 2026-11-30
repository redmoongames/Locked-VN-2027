#include "engine/assets.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include "stb_image.h"

#include "engine/core.h"

namespace fs = std::filesystem;

namespace vz {

namespace {

bool looks_like_root(const fs::path& p) {
  std::error_code ec;
  return fs::is_directory(p / "art", ec) && fs::is_directory(p / "script", ec);
}

fs::path executable_dir() {
  // SDL caches this string internally; it must NOT be freed by the caller.
  const char* base = SDL_GetBasePath();
  if (!base) return {};
  return fs::path(base);
}

}  // namespace

Assets::~Assets() {
  for (auto& entry : cache_) {
    if (entry.second) SDL_DestroyTexture(entry.second);
  }
}

bool Assets::init(SDL_Renderer* renderer, std::string overrideRoot) {
  renderer_ = renderer;
  if (!overrideRoot.empty()) {
    root_ = overrideRoot;
  } else {
    std::vector<fs::path> candidates;
    if (const char* env = SDL_getenv("VZ_ASSETS")) candidates.emplace_back(env);
    const auto exe = executable_dir();
    if (!exe.empty()) {
      candidates.push_back(exe / "assets");
      candidates.push_back(exe / ".." / "assets");
      // macOS bundle: Contents/MacOS/locked -> Contents/Resources/assets
      candidates.push_back(exe / ".." / "Resources" / "assets");
      candidates.push_back(exe / ".." / ".." / "assets");
    }
    candidates.emplace_back(fs::current_path() / "assets");
#ifdef VZ_SOURCE_ASSET_DIR
    candidates.emplace_back(VZ_SOURCE_ASSET_DIR);
#endif
    for (const auto& c : candidates) {
      std::error_code ec;
      if (looks_like_root(c)) {
        root_ = fs::weakly_canonical(c, ec).string();
        break;
      }
    }
  }
  if (root_.empty()) {
    log_warn("assets directory not found (set VZ_ASSETS or place assets/ next to the binary)");
    return false;
  }
  log_info("assets root: %s", root_.c_str());
  return true;
}

std::string Assets::path(std::string_view rel) const {
  if (root_.empty()) return std::string(rel);
  return root_ + "/" + std::string(rel);
}

bool Assets::exists(std::string_view rel) const {
  std::error_code ec;
  return fs::exists(path(rel), ec);
}

bool Assets::read_text(std::string_view rel, std::string& out) const {
  std::ifstream in(path(rel), std::ios::binary);
  if (!in) return false;
  std::ostringstream ss;
  ss << in.rdbuf();
  out = ss.str();
  return true;
}

SDL_Texture* Assets::load(std::string_view rel) {
  int w = 0, h = 0, channels = 0;
  const std::string full = path(rel);
  unsigned char* pixels = stbi_load(full.c_str(), &w, &h, &channels, 4);
  if (!pixels) {
    log_warn("texture not found: %s", full.c_str());
    return nullptr;
  }
  SDL_Texture* tex = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA32,
                                       SDL_TEXTUREACCESS_STATIC, w, h);
  if (!tex) {
    stbi_image_free(pixels);
    log_warn("SDL_CreateTexture failed for %s: %s", full.c_str(), SDL_GetError());
    return nullptr;
  }
  SDL_UpdateTexture(tex, nullptr, pixels, w * 4);
  SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
  SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_LINEAR);
  stbi_image_free(pixels);
  return tex;
}

SDL_Texture* Assets::texture(std::string_view rel) {
  const std::string key(rel);
  if (auto it = cache_.find(key); it != cache_.end()) return it->second;
  if (misses_.count(key)) return nullptr;
  SDL_Texture* tex = load(rel);
  if (!tex) {
    misses_[key] = true;
    return nullptr;
  }
  cache_[key] = tex;
  return tex;
}

SDL_Texture* Assets::texture_any(std::string_view relNoExt0, std::string_view relNoExt1) {
  for (std::string_view base : {relNoExt0, relNoExt1}) {
    if (base.empty()) continue;
    for (const char* ext : {".png", ".jpg", ".jpeg"}) {
      const std::string rel = std::string(base) + ext;
      if (exists(rel)) return texture(rel);
    }
  }
  return nullptr;
}

bool Assets::has_texture(std::string_view rel) { return texture(rel) != nullptr; }

}  // namespace vz
