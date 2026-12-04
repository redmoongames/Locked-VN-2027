#include "Exploration/hoshi_farewell.h"

#include "Engine/assets.h"
#include "json.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

namespace vz {
namespace {
constexpr char directory[] = "Mansion/Cutscenes/Hoshi-Farewell/";
using Json = nlohmann::json;

float smoothstep(float value) {
  const float t = std::clamp(value, 0.f, 1.f);
  return t * t * (3.f - 2.f * t);
}
}

bool HoshiFarewellArt::load(Assets& assets) {
  if (room_) return true;
  try {
    std::string source;
    if (!assets.read_text(std::string(directory) + "timeline.json", source))
      throw std::runtime_error("missing timeline.json");
    const auto manifest = Json::parse(source);
    HoshiFarewellArt next;
    const auto size = manifest.at("size").get<std::array<float, 2>>();
    next.size_ = {size[0], size[1]};
    if (size[0] <= 0 || size[1] <= 0) throw std::runtime_error("invalid canvas size");
    const auto texture = [&](const std::string& file) {
      auto* image = assets.texture(directory + file);
      if (!image) throw std::runtime_error("missing " + file);
      SDL_SetTextureScaleMode(image, SDL_SCALEMODE_NEAREST);
      return image;
    };
    const auto readAtlas = [&](const char* name) {
      const auto& layer = manifest.at("layers").at(name);
      const auto bounds = layer.at("bounds").get<std::array<float, 4>>();
      Atlas atlas;
      atlas.bounds = {bounds[0], bounds[1], bounds[2], bounds[3]};
      atlas.count = layer.at("count").get<int>();
      atlas.columns = layer.at("columns").get<int>();
      atlas.perPage = layer.at("per_page").get<int>();
      if (atlas.count <= 0 || atlas.columns <= 0 || atlas.perPage < atlas.columns ||
          bounds[0] < 0 || bounds[1] < 0 || bounds[2] <= 0 || bounds[3] <= 0 ||
          bounds[0] + bounds[2] > size[0] || bounds[1] + bounds[3] > size[1])
        throw std::runtime_error(std::string("invalid atlas bounds for ") + name);
      int remaining = atlas.count;
      for (const auto& file : layer.at("pages")) {
        const int cels = std::min(atlas.perPage, remaining);
        auto* page = texture(file.get<std::string>());
        if (cels <= 0 || page->w < std::min(atlas.columns, cels) * bounds[2] ||
            page->h < ((cels - 1) / atlas.columns + 1) * bounds[3])
          throw std::runtime_error(std::string("invalid page for ") + name);
        atlas.pages.push_back(page);
        remaining -= cels;
      }
      if (remaining != 0) throw std::runtime_error(std::string("incomplete atlas for ") + name);
      return atlas;
    };
    next.actor_ = readAtlas("hoshi");
    next.floor_ = readAtlas("floor");
    next.corner_ = readAtlas("corners");
    const auto readTrack = [&](const char* name, std::vector<Cel>& track) {
      for (const auto& frame : manifest.at(name)) {
        const auto& actor = frame.at("actor");
        const Cel cel{actor.is_null() ? -1 : actor.get<int>(), frame.at("floor").get<int>()};
        const int ticks = frame.at("ticks").get<int>();
        if (ticks <= 0 || cel.actor < -1 || cel.actor >= next.actor_.count ||
            cel.floor < 0 || cel.floor >= next.floor_.count)
          throw std::runtime_error(std::string("invalid frame in ") + name);
        track.insert(track.end(), ticks, cel);
      }
    };
    readTrack("idle", next.idle_);
    readTrack("transformation", next.transformation_);
    const auto cornerTicks = manifest.at("corner_ticks").get<std::vector<int>>();
    if (int(cornerTicks.size()) != next.corner_.count) throw std::runtime_error("incomplete corner spread");
    for (int i = 0; i < next.corner_.count; ++i) {
      if (cornerTicks[i] <= 0) throw std::runtime_error("invalid corner frame duration");
      next.corners_.insert(next.corners_.end(), cornerTicks[i], i);
    }
    next.fps_ = manifest.at("fps").get<int>();
    next.questionTick_ = manifest.at("question_tick").get<int>();
    next.silhouetteTick_ = manifest.at("silhouette_tick").get<int>();
    if (next.fps_ <= 0 || next.idle_.empty() || next.questionTick_ <= 0 ||
        next.silhouetteTick_ <= next.questionTick_ || next.silhouetteTick_ >= next.collapse_end())
      throw std::runtime_error("invalid dialogue marks");
    const auto& blackout = manifest.at("blackout");
    next.blackoutTicks_ = blackout.at("ticks").get<int>();
    const auto sourceSize = blackout.at("source_size").get<std::array<float, 2>>();
    next.blackoutSourceSize_ = {sourceSize[0], sourceSize[1]};
    for (const auto& beat : blackout.at("exposure_beats")) {
      const auto values = beat.get<std::array<float, 2>>();
      if (values[0] < 0.f || values[1] < 0.f || values[1] > 1.f ||
          (!next.exposureBeats_.empty() && next.exposureBeats_.back().time >= values[0]))
        throw std::runtime_error("invalid blackout exposure curve");
      next.exposureBeats_.push_back({values[0], values[1]});
    }
    if (next.blackoutTicks_ <= 0 || sourceSize[0] <= 0 || sourceSize[1] <= 0 ||
        next.exposureBeats_.empty() || next.exposureBeats_.front().time != 0.f || next.exposureBeats_.back().light != 0.f)
      throw std::runtime_error("incomplete blackout");
    next.room_ = texture("room.png");
    *this = std::move(next);
    return true;
  } catch (const std::exception& e) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Hoshi farewell: %s", e.what());
    return false;
  }
}

void HoshiFarewellArt::Atlas::draw(SDL_Renderer* renderer, const SDL_FRect& viewport,
                                 SDL_FPoint size, int cel) const {
  if (cel < 0) return;
  const int cell = cel % perPage;
  const SDL_FRect source{cell % columns * bounds.w, cell / columns * bounds.h, bounds.w, bounds.h};
  const float sx = viewport.w / size.x, sy = viewport.h / size.y;
  const SDL_FRect dest{viewport.x + bounds.x * sx, viewport.y + bounds.y * sy, bounds.w * sx, bounds.h * sy};
  SDL_RenderTexture(renderer, pages[cel / perPage], &source, &dest);
}

void HoshiFarewellArt::drawBlackout(SDL_Renderer* renderer, const SDL_FRect& viewport, int frame) {
  const float time = float(frame) / fps_;
  const auto next = std::upper_bound(exposureBeats_.begin(), exposureBeats_.end(), time,
                                     [](float at, const ExposureBeat& beat) { return at < beat.time; });
  const auto& previous = *(next - 1);
  const float light = next == exposureBeats_.end() ? previous.light :
      std::lerp(previous.light, next->light, smoothstep((time - previous.time) / (next->time - previous.time)));
  const auto fill = [&](Uint8 alpha) {
    SDL_SetRenderDrawBlendMode(renderer, alpha == 255 ? SDL_BLENDMODE_NONE : SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, alpha);
    SDL_RenderFillRect(renderer, &viewport);
  };
  if (light == 0.f) {
    blackoutTexture_.reset();
    cachedBlackoutFrame_ = -1;
    fill(255);
    return;
  }
  const int width = int(size_.x), height = int(size_.y);
  if (!blackoutTexture_) {
    blackoutTexture_.reset(SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, width, height));
    if (blackoutTexture_) {
      SDL_SetTextureBlendMode(blackoutTexture_.get(), SDL_BLENDMODE_BLEND);
      SDL_SetTextureScaleMode(blackoutTexture_.get(), SDL_SCALEMODE_NEAREST);
    }
  }
  if (frame != cachedBlackoutFrame_) {
    void* pixels = nullptr;
    int pitch = 0;
    if (!blackoutTexture_ || !SDL_LockTexture(blackoutTexture_.get(), nullptr, &pixels, &pitch)) {
      fill(Uint8(std::lround(255.f * (1.f - light))));
      return;
    }
    // Sample the original four-pixel blocks before mapping their opacity to the game canvas.
    const auto sample = [](int pixel, float ratio) { return int((pixel + .5f) * ratio / 4.f) * 4.f + 2.f; };
    const float closeIn = smoothstep(time / 1.67f);
    const float edgeDark = .06f + .41f * closeIn + .32f * (1.f - light);
    const float radius = std::lerp(.61f, .22f, closeIn);
    const float centerX = std::lerp(875.f, 919.f, closeIn);
    const float centerY = std::lerp(542.f, 597.f, closeIn);
    std::vector<float> horizontal(width);
    for (int x = 0; x < width; ++x) {
      const float dx = (sample(x, blackoutSourceSize_.x / width) - centerX) / 975.f;
      horizontal[x] = dx * dx;
    }
    for (int y = 0; y < height; ++y) {
      auto* row = reinterpret_cast<SDL_Color*>(static_cast<Uint8*>(pixels) + y * pitch);
      const float dy = (sample(y, blackoutSourceSize_.y / height) - centerY) / 660.f;
      for (int x = 0; x < width; ++x) {
        const float distance = std::sqrt(horizontal[x] + dy * dy);
        const float edge = smoothstep((distance - radius) / (1.03f - radius));
        row[x] = {0, 0, 0, Uint8(std::lround(255.f * (1.f - light * (1.f - edge * edgeDark))))};
      }
    }
    SDL_UnlockTexture(blackoutTexture_.get());
    cachedBlackoutFrame_ = frame;
  }
  SDL_RenderTexture(renderer, blackoutTexture_.get(), nullptr, &viewport);
}

void HoshiFarewellArt::draw(SDL_Renderer* renderer, const SDL_FRect& viewport, float tick, bool idle) {
  if (!room_) return;
  SDL_RenderTexture(renderer, room_, nullptr, &viewport);
  const int frame = int(tick);
  if (idle || frame < collapse_end()) {
    const auto& cel = idle ? idle_[frame % idle_.size()] : transformation_[frame];
    floor_.draw(renderer, viewport, size_, cel.floor);
    actor_.draw(renderer, viewport, size_, cel.actor);
  } else {
    const int cornerFrame = std::min(frame - collapse_end(), int(corners_.size()) - 1);
    corner_.draw(renderer, viewport, size_, corners_[cornerFrame]);
    if (frame >= corners_end())
      drawBlackout(renderer, viewport, std::min(frame - corners_end(), blackoutTicks_ - 1));
  }
}

}  // namespace vz
