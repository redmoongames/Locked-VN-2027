#pragma once

#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace vz {

enum class Op {
  Nop,
  Say,
  Bg,
  Show,
  Hide,
  Music,
  Sound,
  Effect,
  Choosing,
  Choose,
  Hint,
  Jump,
  Label,
  If,
  Else,
  AddFlag,
  AddGood,
  TheEnd,
  Achievement,
  Stop,
  Animation,
};

struct Instruction {
  Op op = Op::Nop;
  int line = 0;
  std::string a, b, c;
  std::vector<std::string> args;      // extra tokens (choosing labels, hint text)
  std::vector<std::string> segments;  // Say text split by "&&"
  std::vector<int> targets;           // choosing -> pc of each @choose
  int target = -1;                    // jump / if destination
  bool is_choose_target = false;
};

struct Diagnostic {
  bool error = true;
  int line = 0;
  std::string message;
};

struct Program {
  std::vector<Instruction> code;
  std::map<std::string, int> labels;
  std::vector<Diagnostic> diagnostics;
  std::string source_name;

  int errors() const;
  int warnings() const;
  static Program parse(std::string_view text, std::string sourceName = {});

  using AssetChecker = std::function<bool(const Instruction&, std::string& why)>;
  int check_assets(const AssetChecker& checker, std::vector<Diagnostic>* issues) const;

  std::string stats() const;
};

const char* op_name(Op op);

}  // namespace vz
