#include "vn/vm.h"

#include <algorithm>
#include <cmath>

#include "engine/core.h"

namespace vz {

void Vm::restart() {
  pc_ = 0;
  say_pc_ = -1;
  segmentIndex_ = 0;
  typed_ = 0.0f;
  speaker_.clear();
  textBefore_.clear();
  segment_.clear();
  goodPoints_ = 0;
  flags_.clear();
  hints_.clear();
  choiceLabels_.clear();
  choiceEnabled_.clear();
  saysSinceCheckpoint_ = 0;
  state_ = State::Running;
  if (stage_) stage_->reset();
  if (audio_) audio_->stop_music(0.4f);
  run();
}

void Vm::restore(const VmSnapshot& snapshot) {
  flags_ = snapshot.flags;
  goodPoints_ = snapshot.good;
  pc_ = std::clamp(snapshot.pc, 0, static_cast<int>(program_.code.size()));
  say_pc_ = -1;
  segmentIndex_ = 0;
  typed_ = 0.0f;
  textBefore_.clear();
  segment_.clear();
  choiceLabels_.clear();
  choiceEnabled_.clear();
  state_ = State::Running;

  // Re-apply the world state right before the saved line.
  if (pc_ < static_cast<int>(program_.code.size()) && program_.code[pc_].op == Op::Say) {
    const Instruction& say = program_.code[pc_];
    segmentIndex_ = std::clamp(snapshot.segment, 0, static_cast<int>(say.segments.size()) - 1);
    for (int i = 0; i < segmentIndex_; ++i) textBefore_ += say.segments[i];
    speaker_ = say.a;
    segment_ = say.segments[segmentIndex_];
    typed_ = 0.0f;
    state_ = State::Typing;
    return;
  }
  run();
}

void Vm::run() {
  while (pc_ >= 0 && pc_ < static_cast<int>(program_.code.size())) {
    const Instruction& ins = program_.code[pc_];
    if (ins.op == Op::Say) {
      begin_say(ins);
      return;
    }
    if (ins.op == Op::Choosing) {
      choiceLabels_.clear();
      choiceEnabled_.clear();
      for (std::size_t i = 0; i < ins.segments.size(); ++i) {
        std::string label = ins.segments[i];
        std::replace(label.begin(), label.end(), '_', ' ');
        auto hint = hints_.find(static_cast<int>(i));
        if (hint != hints_.end()) label = hint->second;
        choiceLabels_.push_back(label);
        const int threshold = ins.args.size() > i ? std::atoi(ins.args[i].c_str()) : 0;
        choiceEnabled_.push_back(goodPoints_ >= threshold);
      }
      state_ = State::Choice;
      return;
    }
    apply(ins);
  }
  state_ = State::Done;
  if (on_finished) on_finished();
}

void Vm::apply(const Instruction& ins) {
  switch (ins.op) {
    case Op::Bg:
      if (stage_) stage_->set_background(ins.a);
      ++pc_;
      break;
    case Op::Show:
      if (stage_) stage_->show_character(ins.a, ins.b, ins.c);
      ++pc_;
      break;
    case Op::Hide:
      if (stage_) stage_->hide_character(ins.a);
      ++pc_;
      break;
    case Op::Music:
      if (audio_) audio_->play_music(ins.a);
      ++pc_;
      break;
    case Op::Sound:
      if (audio_) audio_->play_sound(ins.a);
      ++pc_;
      break;
    case Op::Effect:
      if (stage_) stage_->play_effect(ins.a, ins.b);
      ++pc_;
      break;
    case Op::AddFlag:
      flags_[ins.a] = true;
      ++pc_;
      break;
    case Op::AddGood:
      ++goodPoints_;
      ++pc_;
      break;
    case Op::If:
      pc_ = flags_[ins.a] ? pc_ + 1 : ins.target;
      break;
    case Op::Jump:
      pc_ = ins.target;
      break;
    case Op::TheEnd:
      if (on_ending) on_ending(std::atoi(ins.a.c_str()));
      ++pc_;
      break;
    case Op::Achievement:
      if (on_achievement) on_achievement(ins.a);
      ++pc_;
      break;
    case Op::Hint:
      hints_[std::atoi(ins.a.c_str()) - 1] = ins.b;
      ++pc_;
      break;
    case Op::Choose:
      ++pc_;  // only reachable by falling through; choices jump directly
      break;
    case Op::Label:
    case Op::Else:
    case Op::Nop:
    case Op::Stop:
    case Op::Animation:
      ++pc_;
      break;
    case Op::Choosing:
    case Op::Say:
      ++pc_;
      break;
  }
}

void Vm::begin_say(const Instruction& ins) {
  say_pc_ = pc_;
  speaker_ = ins.a;
  segmentIndex_ = 0;
  textBefore_.clear();
  segment_ = ins.segments.empty() ? ins.b : ins.segments.front();
  typed_ = 0.0f;
  state_ = State::Typing;
  ++saysSinceCheckpoint_;
  if (saysSinceCheckpoint_ >= 20) {
    saysSinceCheckpoint_ = 0;
    if (on_checkpoint) on_checkpoint();
  }
}

bool Vm::typing_done() const { return typed_ >= static_cast<float>(utf8_length(segment_)); }

bool Vm::typing() const { return state_ == State::Typing && !typing_done(); }

void Vm::update(float dt, float charsPerSecond) {
  if (state_ != State::Typing) return;
  if (typing_done()) {
    state_ = State::Waiting;
    return;
  }
  typed_ += std::max(1.0f, charsPerSecond) * dt;
  if (typing_done()) {
    typed_ = static_cast<float>(utf8_length(segment_));
    state_ = State::Waiting;
  }
}

void Vm::skip_typing() {
  if (state_ != State::Typing) return;
  typed_ = static_cast<float>(utf8_length(segment_));
  state_ = State::Waiting;
}

void Vm::advance() {
  if (state_ == State::Typing) {
    skip_typing();
    return;
  }
  if (state_ == State::Choice) return;
  if (state_ == State::Waiting) {
    const Instruction& say = program_.code[say_pc_];
    if (segmentIndex_ + 1 < static_cast<int>(say.segments.size())) {
      textBefore_ += segment_;
      ++segmentIndex_;
      segment_ = say.segments[segmentIndex_];
      typed_ = 0.0f;
      state_ = State::Typing;
      return;
    }
    ++pc_;
    state_ = State::Running;
    run();
  }
}

void Vm::choose(int option) {
  if (state_ != State::Choice) return;
  if (option < 0 || option >= static_cast<int>(choiceLabels_.size())) return;
  if (!choiceEnabled_[option]) return;
  // The @choosing instruction is at pc_; its @choose targets are resolved in the parser.
  const Instruction& ins = program_.code[pc_];
  if (option >= static_cast<int>(ins.targets.size()) || ins.targets[option] < 0) {
    log_warn("choice %d has no target", option);
    return;
  }
  pc_ = ins.targets[option] + 1;
  choiceLabels_.clear();
  choiceEnabled_.clear();
  state_ = State::Running;
  if (on_checkpoint) on_checkpoint();
  run();
}

std::string Vm::visible_text() const {
  if (state_ != State::Typing && state_ != State::Waiting) return textBefore_ + segment_;
  const int n = static_cast<int>(typed_);
  if (n <= 0) return textBefore_;
  return textBefore_ + segment_.substr(0, utf8_offset(segment_, static_cast<std::size_t>(n)));
}

VmSnapshot Vm::snapshot() const {
  VmSnapshot s;
  s.pc = say_pc_ >= 0 ? say_pc_ : pc_;
  s.segment = segmentIndex_;
  s.good = goodPoints_;
  s.flags = flags_;
  return s;
}

}  // namespace vz
