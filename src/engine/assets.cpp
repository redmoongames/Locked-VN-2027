#include "engine/assets.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include "json.hpp"

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_WINDOWS_UTF8
#include "stb_image.h"

#include "engine/core.h"
#include "engine/location_paths.h"

namespace fs = std::filesystem;

namespace vz {

namespace {

bool looks_like_root(const fs::path& p) {
  std::error_code ec;
  return fs::is_directory(p / "exploration" / "rooms", ec) && fs::is_directory(p / "fonts", ec);
}

fs::path executable_dir() {
  // SDL caches this string internally; it must NOT be freed by the caller.
  const char* base = SDL_GetBasePath();
  if (!base) return {};
  return location_paths::from_utf8(base);
}

}  // namespace

Assets::~Assets() {
  for (auto& entry : cache_) {
    if (entry.second) SDL_DestroyTexture(entry.second);
  }
}

bool Assets::init(SDL_Renderer* renderer, std::string overrideRoot) {
  renderer_ = renderer;
  if (overrideRoot.empty()) {
    if (const char* env = SDL_getenv("VZ_ASSETS"); env && *env) overrideRoot = env;
    else overrideRoot = location_paths::utf8(location_paths::configured_assets());
  }
  if (!overrideRoot.empty()) {
    if (!looks_like_root(location_paths::from_utf8(overrideRoot))) {
      log_warn("assets directory not found: %s", overrideRoot.c_str());
      return false;
    }
    root_ = overrideRoot;
  } else {
    std::vector<fs::path> candidates;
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
        const auto absolute = fs::weakly_canonical(c, ec);
        root_ = location_paths::utf8(ec ? c : absolute);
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
  return fs::exists(location_paths::from_utf8(path(rel)), ec);
}

bool Assets::read_text(std::string_view rel, std::string& out) const {
  std::ifstream in(location_paths::from_utf8(path(rel)), std::ios::binary);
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

// Build a GPU-only palette variant; source PNG stays unchanged and pixels are never resampled.
SDL_Texture* Assets::texture_remapped(std::string_view rel, std::string_view paletteRel) {
  const std::string key = "@palette:" + std::string(paletteRel) + ":" + std::string(rel);
  if (auto it = cache_.find(key); it != cache_.end()) return it->second;
  if (misses_.count(key)) return nullptr;
  int w=0,h=0,channels=0;const std::string full=path(rel);
  unsigned char* pixels=stbi_load(full.c_str(),&w,&h,&channels,4);
  if(!pixels){log_warn("palette texture not found: %s",full.c_str());misses_[key]=true;return nullptr;}
  try {
    std::ifstream in(location_paths::from_utf8(path(paletteRel)));if(!in)throw std::runtime_error("cannot open palette");
    auto json=nlohmann::json::parse(in);std::unordered_map<unsigned,unsigned> colors;
    auto parse=[](const std::string& value)->unsigned {if(value.size()!=7||value[0]!='#'||value.find_first_not_of("0123456789abcdefABCDEF",1)!=std::string::npos)throw std::runtime_error("expected #RRGGBB");return static_cast<unsigned>(std::stoul(value.substr(1),nullptr,16));};
    if(json.contains("colors"))for(auto it=json.at("colors").begin();it!=json.at("colors").end();++it)colors.emplace(parse(it.key()),parse(it.value().get<std::string>()));
    std::vector<unsigned> nearest;
    if(json.contains("nearest_colors"))for(auto& value:json.at("nearest_colors"))nearest.push_back(parse(value.get<std::string>()));
    if(colors.empty()&&nearest.empty())throw std::runtime_error("empty palette");
    int threshold=json.value("alpha_threshold",-1);
    if(threshold < -1 || threshold>255)throw std::runtime_error("invalid alpha threshold");
    bool drop=json.value("drop_partial_alpha",false);
    for(size_t i=0;i<size_t(w)*size_t(h);++i){auto* p=pixels+i*4;if(threshold>=0){if(p[3]<threshold){p[3]=0;continue;}p[3]=255;}else{if(p[3]==0)continue;if(p[3]!=255){if(drop){p[3]=0;continue;}throw std::runtime_error("partial alpha requires explicit handling");}}unsigned source=(unsigned(p[0])<<16)|(unsigned(p[1])<<8)|p[2];auto it=colors.find(source);if(it==colors.end()&&!nearest.empty()){unsigned best=nearest.front();int bestDist=1000000;for(unsigned c:nearest){int dr=int(p[0])-int((c>>16)&255),dg=int(p[1])-int((c>>8)&255),db=int(p[2])-int(c&255);int d=dr*dr+dg*dg+db*db;if(d<bestDist){bestDist=d;best=c;}}it=colors.emplace(source,best).first;}if(it==colors.end())throw std::runtime_error("unmapped source color " + std::to_string(source));unsigned dest=it->second;p[0]=(dest>>16)&255;p[1]=(dest>>8)&255;p[2]=dest&255;}
    SDL_Texture* tex=SDL_CreateTexture(renderer_,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,w,h);
    if(!tex)throw std::runtime_error(SDL_GetError());
    if(!SDL_UpdateTexture(tex,nullptr,pixels,w*4)){SDL_DestroyTexture(tex);throw std::runtime_error(SDL_GetError());}
    SDL_SetTextureBlendMode(tex,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(tex,SDL_SCALEMODE_NEAREST);
    stbi_image_free(pixels);cache_[key]=tex;return tex;
  } catch(const std::exception& e) {log_warn("palette %s for %s: %s",std::string(paletteRel).c_str(),full.c_str(),e.what());stbi_image_free(pixels);misses_[key]=true;return nullptr;}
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
