#pragma once

#include <functional>
#include <map>
#include <string>
#include <vector>

#include "engine/audio.h"
#include "vn/script.h"
#include "vn/stage.h"

namespace vz {

struct VmSnapshot {
  int pc = 0;
  int segment = 0;
  int good = 0;
  std::map<std::string, bool> flags;
};

// Executes compiled script instructions and owns the dialogue typing state.
class Vm {
 public:
  void set_program(const Program& program) { program_ = program; }
  const Program& program() const { return program_; }
  void set_stage(Stage* stage) { stage_ = stage; }
  void set_audio(Audio* audio) { audio_ = audio; }

  void restart();
  void update(float dt, float charsPerSecond);
  void advance();
  void choose(int option);
  void skip_typing();

  bool done() const { return state_ == State::Done; }
  bool waiting_choice() const { return state_ == State::Choice; }
  bool typing() const;

  const std::string& speaker() const { return speaker_; }
  std::string visible_text() const;
  int choice_count() const { return static_cast<int>(choiceLabels_.size()); }
  const std::string& choice_label(int i) const { return choiceLabels_[i]; }
  bool choice_enabled(int i) const { return choiceEnabled_[i]; }

  int good_points() const { return goodPoints_; }
  const std::map<std::string, bool>& flags() const { return flags_; }
  VmSnapshot snapshot() const;
  void restore(const VmSnapshot& snapshot);

  std::function<void(const std::string&)> on_achievement;
  std::function<void(int)> on_ending;
  std::function<void()> on_checkpoint;
  std::function<void()> on_finished;

 private:
  enum class State { Running, Typing, Waiting, Choice, Done };
  void run();
  void begin_say(const Instruction& ins);
  void apply(const Instruction& ins);
  bool typing_done() const;

  Program program_;
  Stage* stage_ = nullptr;
  Audio* audio_ = nullptr;

  State state_ = State::Done;
  int pc_ = 0;
  int say_pc_ = -1;
  int segmentIndex_ = 0;
  float typed_ = 0.0f;
  std::string speaker_;
  std::string textBefore_;
  std::string segment_;
  int goodPoints_ = 0;
  std::map<std::string, bool> flags_;
  std::map<int, std::string> hints_;
  std::vector<std::string> choiceLabels_;
  std::vector<bool> choiceEnabled_;
  int saysSinceCheckpoint_ = 0;
};

}  // namespace vz
