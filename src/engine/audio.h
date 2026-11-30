#pragma once

#include <memory>
#include <string>
#include <vector>

#include "engine/assets.h"

namespace vz {

// Music (crossfaded, looping) and one-shot sound effects on top of miniaudio.
class Audio {
 public:
  Audio() = default;
  ~Audio();
  Audio(const Audio&) = delete;
  Audio& operator=(const Audio&) = delete;

  bool init(Assets& assets);
  void set_music_volume(float v);
  void set_sfx_volume(float v);
  float music_volume() const { return musicVolume_; }
  float sfx_volume() const { return sfxVolume_; }

  void play_music(const std::string& name, float fadeInSeconds = 1.5f);
  void stop_music(float fadeSeconds = 0.8f);
  void play_sound(const std::string& name);
  void update(float dt);

  const std::string& current_music() const { return current_; }
  bool available() const { return engineReady_; }

 private:
  struct Track;
  std::string resolve(const char* folder, const std::string& name) const;

  Assets* assets_ = nullptr;
  void* engine_ = nullptr;  // ma_engine
  void* musicGroup_ = nullptr;
  void* sfxGroup_ = nullptr;
  bool engineReady_ = false;
  float musicVolume_ = 0.75f;
  float sfxVolume_ = 0.9f;
  std::string current_;
  std::vector<Track*> tracks_;
};

}  // namespace vz
