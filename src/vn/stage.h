#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <vector>

#include "engine/assets.h"
#include "engine/core.h"

namespace vz {

// Everything that is drawn behind the dialogue box: backgrounds, Hoshi, effects.
class Stage {
 public:
  void init(Assets& assets);
  void reset();

  void set_background(const std::string& name);
  void show_character(const std::string& who, const std::string& pose, const std::string& expression);
  void hide_character(const std::string& who);
  void play_effect(const std::string& kind, const std::string& param);
  void update(float dt);
  void draw(SDL_Renderer* renderer);

  const std::string& background() const { return backgroundName_; }
  const std::string& pose() const { return poseName_; }
  const std::string& expression() const { return expressionName_; }
  bool character_visible() const { return characterVisible_; }

  void restore(const std::string& bg, const std::string& pose, const std::string& expr);

 private:
  struct BgLayer {
    SDL_Texture* texture = nullptr;
    float alpha = 0.0f;
    float target = 1.0f;
  };
  void draw_character(SDL_Renderer* renderer);
  void draw_effects(SDL_Renderer* renderer);

  Assets* assets_ = nullptr;
  std::vector<BgLayer> layers_;
  std::string backgroundName_;

  SDL_Texture* poseTexture_ = nullptr;
  SDL_Texture* expressionTexture_ = nullptr;
  std::string poseName_ = "idle";
  std::string expressionName_ = "idle";
  bool characterVisible_ = false;
  float characterAlpha_ = 0.0f;

  float shakeTime_ = 0.0f;
  float flashAlpha_ = 0.0f;
  float vignetteAlpha_ = 0.0f;
  float vignetteDir_ = 0.0f;
  float amnesiaAlpha_ = 0.0f;
  float amnesiaTarget_ = 0.0f;
  float confettiTime_ = 0.0f;
  struct Particle {
    float x, y, vx, vy, size;
    Color color;
  };
  std::vector<Particle> particles_;
};

}  // namespace vz
