#include <cstdio>
#include <string>

#include "vn/script.h"

namespace {

int failures = 0;

void check(bool cond, const char* what) {
  if (!cond) {
    std::fprintf(stderr, "FAIL: %s\n", what);
    ++failures;
  }
}

}  // namespace

int main() {
  {
    const std::string src =
        "// comment\n"
        "hsi :: Привет && как дела\n"
        "@jump second\n"
        "@metka first\n"
        "hsi :: unreachable\n"
        "@metka second\n"
        "@if Glass\n"
        "hsi :: glass\n"
        "@jump\n"
        "@else\n"
        "hsi :: no glass\n"
        "@jump\n"
        "@metka after\n"
        "hsi :: end\n";
    auto p = vz::Program::parse(src, "inline");
    check(p.errors() == 0, "sample script has no errors");
    check(p.code.size() >= 9, "instructions parsed");
    check(p.labels.count("second") == 1, "label second");
    const auto& say = p.code[0];
    check(say.op == vz::Op::Say, "first instruction is say");
    check(say.segments.size() == 2, "&& splits into two segments");
    check(say.a == "hsi", "speaker parsed");
    int jumps = 0;
    for (const auto& ins : p.code) {
      if (ins.op == vz::Op::Jump) {
        ++jumps;
        check(ins.target > 0, "jump target resolved");
      }
      if (ins.op == vz::Op::If) check(ins.target > 0, "if target resolved");
    }
    check(jumps == 3, "three jumps");
  }

  {
    auto p = vz::Program::parse("@jump nowhere\n", "bad");
    check(p.errors() == 1, "unknown label is an error");
  }

  {
    auto p = vz::Program::parse("hsi no separator\n", "narration");
    check(p.errors() == 0, "narration line is tolerated");
    check(p.code.size() == 1 && p.code[0].op == vz::Op::Say, "narration parsed as a say");
    check(p.code[0].a.empty(), "narration has no speaker");
    check(p.warnings() >= 1, "narration produces a warning");
  }

  {
    auto p = vz::Program::parse("hsi ::\n", "empty");
    check(p.errors() == 1, "empty dialogue text is an error");
  }

  {
    auto p = vz::Program::parse(
        "@choosing 2 0 0 Да Нет\n"
        "@choose 1\n"
        "@jump done\n"
        "@choose 2\n"
        "@jump done\n"
        "@metka done\n"
        "hsi :: end\n",
        "choice");
    check(p.errors() == 0, "choice script parses");
    bool found = false;
    for (const auto& ins : p.code) {
      if (ins.op == vz::Op::Choosing) {
        found = true;
        check(ins.targets.size() == 3, "three choice slots");
        check(ins.targets[0] >= 0 && ins.targets[1] >= 0, "choice targets resolved");
        check(ins.segments.size() == 2 && ins.segments[0] == "Да", "choice labels");
      }
    }
    check(found, "choosing instruction present");
  }

  if (failures == 0) std::printf("all script tests passed\n");
  return failures == 0 ? 0 : 1;
}
