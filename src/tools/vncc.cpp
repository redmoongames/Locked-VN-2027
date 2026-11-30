#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "vn/asset_aliases.h"
#include "vn/script.h"

namespace fs = std::filesystem;

int main(int argc, char** argv) {
  if (argc < 2) {
    std::fprintf(stderr,
                 "vncc — script compiler / checker for Locked-VN-2027\n"
                 "Usage: vncc <script.txt> [--assets DIR] [--quiet]\n");
    return 2;
  }
  const std::string scriptPath = argv[1];
  std::string assetsDir;
  bool quiet = false;
  for (int i = 2; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--assets" && i + 1 < argc) assetsDir = argv[++i];
    else if (arg == "--quiet") quiet = true;
  }

  std::ifstream in(scriptPath, std::ios::binary);
  if (!in) {
    std::fprintf(stderr, "cannot open %s\n", scriptPath.c_str());
    return 2;
  }
  std::ostringstream ss;
  ss << in.rdbuf();
  const std::string source = ss.str();

  auto program = vz::Program::parse(source, scriptPath);

  std::vector<vz::Diagnostic> issues;
  int missing = 0;
  if (!assetsDir.empty()) {
    missing = program.check_assets(
        [&](const vz::Instruction& ins, std::string& why) {
          auto exists = [&](const std::string& rel) { return fs::exists(fs::path(assetsDir) / rel); };
          switch (ins.op) {
            case vz::Op::Bg:
              if (!exists("art/bg/" + ins.a + ".png") && !exists("art/bg/" + ins.a + ".jpg")) {
                why = "missing background: " + ins.a;
                return false;
              }
              break;
            case vz::Op::Show:
              if (!exists("art/hoshi/poses/" + ins.b + ".png")) {
                why = "missing pose: " + ins.b;
                return false;
              }
              if (ins.c != "none" && !exists("art/hoshi/expressions/" + ins.c + ".png")) {
                why = "missing expression: " + ins.c;
                return false;
              }
              break;
            case vz::Op::Music: {
              const std::string name = vz::canonical_asset_name(ins.a);
              if (!exists("audio/music/" + name + ".ogg") && !exists("audio/music/" + name + ".mp3") &&
                  !exists("audio/sfx/" + name + ".mp3")) {
                why = "missing music: " + ins.a;
                return false;
              }
              break;
            }
            case vz::Op::Sound: {
              const std::string name = vz::canonical_asset_name(ins.a);
              if (!exists("audio/sfx/" + name + ".ogg") && !exists("audio/sfx/" + name + ".mp3") &&
                  !exists("audio/sfx/" + name + ".wav") && !exists("audio/music/" + name + ".mp3")) {
                why = "missing sound: " + ins.a;
                return false;
              }
              break;
            }
            default:
              break;
          }
          return true;
        },
        &issues);
  }

  std::printf("%s\n", program.stats().c_str());
  if (!assetsDir.empty()) std::printf("missing asset references: %d\n", missing);
  if (!quiet) {
    for (const auto& d : issues) {
      std::printf("%s:%d: warning: %s\n", scriptPath.c_str(), d.line, d.message.c_str());
    }
    for (const auto& d : program.diagnostics) {
      std::printf("%s:%d: %s %s\n", scriptPath.c_str(), d.line, d.error ? "error:" : "warning:",
                  d.message.c_str());
    }
  }
  return program.errors() > 0 ? 1 : 0;
}
