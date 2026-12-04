#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "Engine/assets.h"

namespace vz {

// Music (crossfaded, looping) and one-shot sound effects on top of miniaudio.
class Audio {
 public:
  Audio();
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
  void set_looping_sound(std::string_view name, float gain);
  void pause_effects(bool paused);
  void clear_effects();
  void update(float dt);

  const std::string& current_music() const { return current_; }
  bool available() const { return engineReady_; }

 private:
  struct Track;
  std::string resolve(const char* folder, const std::string& name) const;
  void stop_looping_sound();

  Assets* assets_ = nullptr;
  void* engine_ = nullptr;  // ma_engine
  void* musicGroup_ = nullptr;
  void* sfxGroup_ = nullptr;
  bool engineReady_ = false;
  float musicVolume_ = 0.75f;
  float sfxVolume_ = 0.9f;
  std::string current_;
  std::vector<Track*> tracks_;
  std::vector<std::unique_ptr<Track>> effects_;
  std::unique_ptr<Track> loopingSound_;
};

}  // namespace vz
