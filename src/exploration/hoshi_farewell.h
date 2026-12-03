#pragma once

#include <SDL3/SDL.h>

#include <memory>
#include <vector>

namespace vz {

class Assets;

class HoshiFarewellArt {
 public:
  bool load(Assets& assets);
  void draw(SDL_Renderer* renderer, const SDL_FRect& viewport, float tick, bool idle);

  int fps() const { return fps_; }
  int question_tick() const { return questionTick_; }
  int silhouette_tick() const { return silhouetteTick_; }
  int collapse_end() const { return int(transformation_.size()); }
  int corners_end() const { return collapse_end() + int(corners_.size()); }
  int blackout_end() const { return corners_end() + blackoutTicks_; }

 private:
  struct Atlas {
    SDL_FRect bounds{};
    int count = 0, columns = 0, perPage = 0;
    std::vector<SDL_Texture*> pages;

    void draw(SDL_Renderer* renderer, const SDL_FRect& viewport, SDL_FPoint size, int cel) const;
  };
  struct Cel {
    int actor, floor;
  };
  struct ExposureBeat {
    float time, light;
  };

  void drawBlackout(SDL_Renderer* renderer, const SDL_FRect& viewport, int frame);

  SDL_FPoint size_{};
  SDL_Texture* room_ = nullptr;
  Atlas actor_, floor_, corner_;
  std::vector<Cel> idle_, transformation_;
  std::vector<int> corners_;
  std::vector<ExposureBeat> exposureBeats_;
  SDL_FPoint blackoutSourceSize_{};
  std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> blackoutTexture_{nullptr, &SDL_DestroyTexture};
  int blackoutTicks_ = 0, cachedBlackoutFrame_ = -1;
  int fps_ = 25, questionTick_ = 55, silhouetteTick_ = 101;
};

}  // namespace vz
