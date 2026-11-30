#include "vn/stage.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "engine/core.h"

namespace vz {

namespace {
constexpr float kFadeSeconds = 0.35f;
}

void Stage::init(Assets& assets) {
  assets_ = &assets;
  reset();
}

void Stage::reset() {
  layers_.clear();
  backgroundName_.clear();
  poseTexture_ = nullptr;
  expressionTexture_ = nullptr;
  poseName_ = "idle";
  expressionName_ = "idle";
  characterVisible_ = false;
  characterAlpha_ = 0.0f;
  shakeTime_ = 0.0f;
  flashAlpha_ = 0.0f;
  vignetteAlpha_ = 0.0f;
  vignetteDir_ = 0.0f;
  amnesiaAlpha_ = 0.0f;
  amnesiaTarget_ = 0.0f;
  confettiTime_ = 0.0f;
  particles_.clear();
}

void Stage::set_background(const std::string& name) {
  if (!assets_ || name.empty() || name == backgroundName_) return;
  SDL_Texture* tex = assets_->texture_any("art/bg/" + name);
  if (!tex) {
    log_warn("background missing: %s", name.c_str());
    return;
  }
  for (auto& layer : layers_) layer.target = 0.0f;
  layers_.push_back({tex, 0.0f, 1.0f});
  if (layers_.size() > 3) layers_.erase(layers_.begin());
  backgroundName_ = name;
  log_info("stage: bg=%s", name.c_str());
}

void Stage::show_character(const std::string& who, const std::string& pose,
                           const std::string& expression) {
  (void)who;
  if (!assets_) return;
  SDL_Texture* poseTex = assets_->texture_any("art/hoshi/poses/" + pose);
  if (poseTex) {
    poseTexture_ = poseTex;
    poseName_ = pose;
  } else {
    log_warn("pose missing: %s", pose.c_str());
  }
  SDL_Texture* exprTex = nullptr;
  if (expression != "none") {
    exprTex = assets_->texture_any("art/hoshi/expressions/" + expression);
    if (!exprTex) log_warn("expression missing: %s", expression.c_str());
  }
  expressionTexture_ = exprTex;
  expressionName_ = expression;
  characterVisible_ = true;
  log_info("stage: show %s pose=%s expr=%s", who.c_str(), pose.c_str(), expression.c_str());
}

void Stage::hide_character(const std::string& who) {
  (void)who;
  characterVisible_ = false;
}

void Stage::restore(const std::string& bg, const std::string& pose, const std::string& expr) {
  if (!bg.empty()) {
    SDL_Texture* tex = assets_ ? assets_->texture_any("art/bg/" + bg) : nullptr;
    if (tex) {
      layers_.clear();
      layers_.push_back({tex, 1.0f, 1.0f});
      backgroundName_ = bg;
    }
  }
  if (!pose.empty()) show_character("Hoshi", pose, expr);
  characterAlpha_ = characterVisible_ ? 1.0f : 0.0f;
}

void Stage::play_effect(const std::string& kind, const std::string& param) {
  if (kind == "confetty") {
    confettiTime_ = 4.0f;
    particles_.clear();
    for (int i = 0; i < 140; ++i) {
      Particle p;
      p.x = static_cast<float>(std::rand() % 1920);
      p.y = -static_cast<float>(std::rand() % 1200);
      p.vx = static_cast<float>(std::rand() % 80 - 40);
      p.vy = 140.0f + static_cast<float>(std::rand() % 220);
      p.size = 6.0f + static_cast<float>(std::rand() % 8);
      static const Color palette[] = {Color::rgb(240, 70, 70), Color::rgb(250, 200, 60),
                                      Color::rgb(70, 200, 120), Color::rgb(90, 160, 250),
                                      Color::rgb(230, 120, 220)};
      p.color = palette[std::rand() % 5];
      particles_.push_back(p);
    }
  } else if (kind == "transition") {
    if (param == "fashion") {
      flashAlpha_ = 1.0f;
    } else if (param == "viniette") {
      vignetteDir_ = 1.0f;
    } else if (param == "amnesia") {
      amnesiaTarget_ = 1.0f;
    } else if (param == "amnesia_off") {
      amnesiaTarget_ = 0.0f;
    }
  } else if (kind == "shake") {
    shakeTime_ = 0.55f;
  }
}

void Stage::update(float dt) {
  for (auto& layer : layers_) {
    const float step = dt / kFadeSeconds;
    if (layer.alpha < layer.target) layer.alpha = std::min(layer.target, layer.alpha + step);
    else if (layer.alpha > layer.target) layer.alpha = std::max(layer.target, layer.alpha - step);
  }
  layers_.erase(std::remove_if(layers_.begin(), layers_.end(),
                               [](const BgLayer& l) { return l.target <= 0.0f && l.alpha <= 0.01f; }),
                layers_.end());

  const float charTarget = characterVisible_ ? 1.0f : 0.0f;
  const float charStep = dt / 0.3f;
  if (characterAlpha_ < charTarget) characterAlpha_ = std::min(charTarget, characterAlpha_ + charStep);
  else if (characterAlpha_ > charTarget) characterAlpha_ = std::max(charTarget, characterAlpha_ - charStep);

  if (shakeTime_ > 0.0f) shakeTime_ = std::max(0.0f, shakeTime_ - dt);
  if (flashAlpha_ > 0.0f) flashAlpha_ = std::max(0.0f, flashAlpha_ - dt / 0.55f);
  if (vignetteDir_ != 0.0f) {
    vignetteAlpha_ += vignetteDir_ * dt / 0.8f;
    if (vignetteAlpha_ >= 0.85f) {
      vignetteAlpha_ = 0.85f;
      vignetteDir_ = -1.0f;
    }
    if (vignetteAlpha_ <= 0.0f) {
      vignetteAlpha_ = 0.0f;
      vignetteDir_ = 0.0f;
    }
  }
  if (amnesiaAlpha_ != amnesiaTarget_) {
    const float step = dt / 0.9f;
    if (amnesiaAlpha_ < amnesiaTarget_) amnesiaAlpha_ = std::min(amnesiaTarget_, amnesiaAlpha_ + step);
    else amnesiaAlpha_ = std::max(amnesiaTarget_, amnesiaAlpha_ - step);
  }

  if (confettiTime_ > 0.0f) {
    confettiTime_ = std::max(0.0f, confettiTime_ - dt);
    for (auto& p : particles_) {
      p.x += p.vx * dt;
      p.y += p.vy * dt;
      p.vy += 60.0f * dt;
    }
    particles_.erase(std::remove_if(particles_.begin(), particles_.end(),
                                    [](const Particle& p) { return p.y > 1120.0f; }),
                     particles_.end());
  }
}

void Stage::draw_character(SDL_Renderer* renderer) {
  if (!poseTexture_ || characterAlpha_ <= 0.01f) return;
  const float h = 1080.0f;
  float w = 607.5f;
  SDL_GetTextureSize(poseTexture_, &w, nullptr);
  w = h * (w / 1280.0f);
  const float x = (kVirtualWidth - w) * 0.5f;
  SDL_SetTextureAlphaMod(poseTexture_, static_cast<Uint8>(characterAlpha_ * 255.0f));
  const SDL_FRect dst{x, 0.0f, w, h};
  SDL_RenderTexture(renderer, poseTexture_, nullptr, &dst);
  if (expressionTexture_) {
    SDL_SetTextureAlphaMod(expressionTexture_, static_cast<Uint8>(characterAlpha_ * 255.0f));
    SDL_RenderTexture(renderer, expressionTexture_, nullptr, &dst);
  }
}

void Stage::draw_effects(SDL_Renderer* renderer) {
  if (amnesiaAlpha_ > 0.0f) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, static_cast<Uint8>(amnesiaAlpha_ * 255.0f));
    const SDL_FRect full{0, 0, kVirtualWidth, kVirtualHeight};
    SDL_RenderFillRect(renderer, &full);
  }
  if (vignetteAlpha_ > 0.0f) {
    SDL_Texture* tex = assets_ ? assets_->texture_any("art/ui/vignette") : nullptr;
    if (tex) {
      SDL_SetTextureAlphaMod(tex, static_cast<Uint8>(vignetteAlpha_ * 255.0f));
      const SDL_FRect full{0, 0, kVirtualWidth, kVirtualHeight};
      SDL_RenderTexture(renderer, tex, nullptr, &full);
    }
  }
  if (flashAlpha_ > 0.0f) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, static_cast<Uint8>(flashAlpha_ * 255.0f));
    const SDL_FRect full{0, 0, kVirtualWidth, kVirtualHeight};
    SDL_RenderFillRect(renderer, &full);
  }
  if (!particles_.empty()) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (const auto& p : particles_) {
      SDL_SetRenderDrawColor(renderer, p.color.r, p.color.g, p.color.b, 230);
      const SDL_FRect r{p.x, p.y, p.size, p.size * 1.4f};
      SDL_RenderFillRect(renderer, &r);
    }
  }
}

void Stage::draw(SDL_Renderer* renderer) {
  float shakeX = 0.0f;
  if (shakeTime_ > 0.0f) {
    shakeX = std::sin(shakeTime_ * 70.0f) * 14.0f;
  }

  SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
  for (const auto& layer : layers_) {
    if (!layer.texture || layer.alpha <= 0.01f) continue;
    SDL_SetTextureAlphaMod(layer.texture, static_cast<Uint8>(layer.alpha * 255.0f));
    const SDL_FRect dst{-24.0f + shakeX, -14.0f, kVirtualWidth + 48.0f, kVirtualHeight + 28.0f};
    SDL_RenderTexture(renderer, layer.texture, nullptr, &dst);
  }
  if (shakeX != 0.0f) {
    // character shakes with the background: shift via clip-free offset
  }
  draw_character(renderer);
  draw_effects(renderer);
}

}  // namespace vz
