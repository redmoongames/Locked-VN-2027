#include "Engine/audio.h"

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include <algorithm>
#include <cstring>
#include <map>
#include <string_view>

#include "Engine/core.h"
#include "Engine/asset_aliases.h"

namespace vz {

struct Audio::Track {
  ma_sound sound{};
  bool initialized = false;
  bool fadingOut = false;
  float fadeOutLeft = 0.0f;
  std::string name;
};

Audio::Audio() = default;

Audio::~Audio() {
  clear_effects();
  for (auto* track : tracks_) {
    if (track->initialized) {
      ma_sound_stop(&track->sound);
      ma_sound_uninit(&track->sound);
    }
    delete track;
  }
  tracks_.clear();
  if (engineReady_) {
    auto* engine = static_cast<ma_engine*>(engine_);
    ma_engine_stop(engine);
    SDL_Delay(40);  // let the audio thread drain before tearing the graph down
    SDL_Delay(40);
    if (sfxGroup_) {
      ma_sound_group_uninit(static_cast<ma_sound_group*>(sfxGroup_));
      delete static_cast<ma_sound_group*>(sfxGroup_);
    }
    if (musicGroup_) {
      ma_sound_group_uninit(static_cast<ma_sound_group*>(musicGroup_));
      delete static_cast<ma_sound_group*>(musicGroup_);
    }
    ma_engine_uninit(engine);
    delete engine;
  }
}

bool Audio::init(Assets& assets) {
  assets_ = &assets;
  auto* engine = new ma_engine();
  if (ma_engine_init(nullptr, engine) != MA_SUCCESS) {
    log_warn("audio device unavailable, running silent");
    delete engine;
    return false;
  }
  engine_ = engine;
  auto* music = new ma_sound_group();
  auto* sfx = new ma_sound_group();
  if (ma_sound_group_init(engine, 0, nullptr, music) != MA_SUCCESS ||
      ma_sound_group_init(engine, 0, nullptr, sfx) != MA_SUCCESS) {
    log_warn("audio groups failed");
    return false;
  }
  ma_sound_group_set_volume(music, musicVolume_);
  ma_sound_group_set_volume(sfx, sfxVolume_);
  musicGroup_ = music;
  sfxGroup_ = sfx;
  engineReady_ = true;
  return true;
}

std::string Audio::resolve(const char* folder, const std::string& name) const {
  if (!assets_) return {};
  const std::string resolved = canonical_asset_name(name);
  const char* other = std::string_view(folder) == "Music" ? "SFX" : "Music";
  for (const char* dir : {folder, other}) {
    for (const char* ext : {".ogg", ".mp3", ".wav"}) {
      const std::string rel = std::string(dir) + "/" + resolved + ext;
      if (assets_->exists(rel)) return assets_->path(rel);
    }
  }
  return {};
}

void Audio::set_music_volume(float v) {
  musicVolume_ = std::clamp(v, 0.0f, 1.0f);
  if (musicGroup_) ma_sound_group_set_volume(static_cast<ma_sound_group*>(musicGroup_), musicVolume_);
}

void Audio::set_sfx_volume(float v) {
  sfxVolume_ = std::clamp(v, 0.0f, 1.0f);
  if (sfxGroup_) ma_sound_group_set_volume(static_cast<ma_sound_group*>(sfxGroup_), sfxVolume_);
}

void Audio::play_music(const std::string& name, float fadeInSeconds) {
  if (!engineReady_ || name.empty()) return;
  if (current_ == name) return;
  const std::string file = resolve("Music", name);
  if (file.empty()) {
    log_warn("music not found: %s", name.c_str());
    return;
  }
  stop_music(0.8f);
  auto* track = new Track();
  auto* engine = static_cast<ma_engine*>(engine_);
  const ma_result res = ma_sound_init_from_file(engine, file.c_str(), MA_SOUND_FLAG_STREAM,
                                                static_cast<ma_sound_group*>(musicGroup_),
                                                nullptr, &track->sound);
  if (res != MA_SUCCESS) {
    log_warn("failed to open music: %s", file.c_str());
    return;
  }
  track->initialized = true;
  track->name = name;
  ma_sound_set_looping(&track->sound, MA_TRUE);
  ma_sound_set_fade_in_milliseconds(&track->sound, 0.0f, 1.0f,
                                    static_cast<ma_uint64>(fadeInSeconds * 1000.0f));
  ma_sound_start(&track->sound);
  tracks_.push_back(track);
  current_ = name;
}

void Audio::stop_music(float fadeSeconds) {
  if (!engineReady_) return;
  for (auto& track : tracks_) {
    if (!track->initialized || track->fadingOut) continue;
        ma_sound_set_fade_in_milliseconds(&track->sound, -1.0f, 0.0f,
                                      static_cast<ma_uint64>(fadeSeconds * 1000.0f));
    track->fadingOut = true;
    track->fadeOutLeft = fadeSeconds;
  }
  current_.clear();
}

void Audio::play_sound(const std::string& name) {
  if (!engineReady_ || name.empty()) return;
  const std::string file = resolve("SFX", name);
  if (file.empty()) {
    log_warn("sound not found: %s", name.c_str());
    return;
  }
  auto track = std::make_unique<Track>();
  const auto status = ma_sound_init_from_file(static_cast<ma_engine*>(engine_), file.c_str(),
      MA_SOUND_FLAG_ASYNC, static_cast<ma_sound_group*>(sfxGroup_), nullptr, &track->sound);
  if (status != MA_SUCCESS) return;
  ma_sound_start(&track->sound);
  effects_.push_back(std::move(track));
}

void Audio::pause_effects(bool paused) {
  if (!sfxGroup_) return;
  auto* group = static_cast<ma_sound_group*>(sfxGroup_);
  if (paused) ma_sound_group_stop(group);
  else ma_sound_group_start(group);
}

void Audio::clear_effects() {
  stop_looping_sound();
  for (auto& track : effects_) ma_sound_uninit(&track->sound);
  effects_.clear();
}

void Audio::stop_looping_sound() {
  if (!loopingSound_) return;
  if (loopingSound_->initialized) {
    ma_sound_stop(&loopingSound_->sound);
    ma_sound_uninit(&loopingSound_->sound);
  }
  loopingSound_.reset();
}

void Audio::set_looping_sound(std::string_view name, float gain) {
  if (!engineReady_) return;
  if (name.empty() || gain <= 0.f) {
    stop_looping_sound();
    return;
  }
  if (!loopingSound_ || loopingSound_->name != name) {
    stop_looping_sound();
    loopingSound_ = std::make_unique<Track>();
    auto& track = *loopingSound_;
    track.name = name;
    const auto file = resolve("SFX", track.name);
    if (file.empty() || ma_sound_init_from_file(static_cast<ma_engine*>(engine_), file.c_str(), 0,
          static_cast<ma_sound_group*>(sfxGroup_), nullptr, &track.sound) != MA_SUCCESS) {
      log_warn("failed to open looping sound: %s", track.name.c_str());
      return;
    }
    track.initialized = true;
    ma_sound_set_spatialization_enabled(&track.sound, MA_FALSE);
    ma_sound_set_looping(&track.sound, MA_TRUE);
    ma_sound_set_volume(&track.sound, std::min(gain, 1.f));
    ma_sound_start(&track.sound);
    return;
  }
  if (loopingSound_->initialized) ma_sound_set_volume(&loopingSound_->sound, std::min(gain, 1.f));
}

void Audio::update(float dt) {
  std::erase_if(effects_, [](const auto& track) {
    if (!ma_sound_at_end(&track->sound)) return false;
    ma_sound_uninit(&track->sound);
    return true;
  });
  for (std::size_t i = 0; i < tracks_.size();) {
    Track* track = tracks_[i];
    if (track->initialized && track->fadingOut) {
      track->fadeOutLeft -= dt;
      if (track->fadeOutLeft <= 0.0f) {
        ma_sound_stop(&track->sound);
        ma_sound_uninit(&track->sound);
        track->initialized = false;
      }
    }
    if (!track->initialized) {
      delete track;
      tracks_.erase(tracks_.begin() + static_cast<std::ptrdiff_t>(i));
      continue;
    }
    ++i;
  }
}

}  // namespace vz
