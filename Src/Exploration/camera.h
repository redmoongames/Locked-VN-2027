#pragma once

#include <algorithm>
#include <cmath>

namespace vz {

// Positions are in world pixels. Quantization is applied only by the renderer.
class ExplorationCamera {
 public:
  void configure(float worldWidth, float worldHeight, float viewWidth, float viewHeight) {
    worldWidth_ = worldWidth;
    worldHeight_ = worldHeight;
    viewWidth_ = viewWidth;
    viewHeight_ = viewHeight;
    x_ = constrain(x_, worldWidth_, viewWidth_);
    y_ = constrain(y_, worldHeight_, viewHeight_);
  }

  void reset(float playerX, float playerY) {
    x_ = constrain(playerX - viewWidth_ / 2.f, worldWidth_, viewWidth_);
    y_ = constrain(playerY - viewHeight_ / 2.f, worldHeight_, viewHeight_);
  }

  void update(float playerX, float playerY, float dt) {
    const float alpha = 1.f - std::exp(-8.f * std::max(0.f, dt));
    x_ = followAxis(x_, playerX, worldWidth_, viewWidth_, 0.32f, alpha);
    y_ = followAxis(y_, playerY, worldHeight_, viewHeight_, 0.28f, alpha);
  }

  float x() const { return x_; }
  float y() const { return y_; }

 private:
  static float constrain(float pos, float world, float view) {
    return world <= view ? (world - view) / 2.f : std::clamp(pos, 0.f, world - view);
  }
  static float followAxis(float pos, float player, float world, float view, float zone, float alpha) {
    if (world <= view) return (world - view) / 2.f;
    pos = constrain(pos, world, view);
    const float min = view * (1.f - zone) / 2.f;
    const float max = view * (1.f + zone) / 2.f;
    const float relative = player - pos;
    float target = pos;
    if (relative < min) target = player - min;
    else if (relative > max) target = player - max;
    target = constrain(target, world, view);
    return constrain(pos + (target - pos) * alpha, world, view);
  }
  float x_=0, y_=0, worldWidth_=0, worldHeight_=0, viewWidth_=1, viewHeight_=1;
};

} // namespace vz
