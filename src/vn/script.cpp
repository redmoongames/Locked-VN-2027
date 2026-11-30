#include "vn/script.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace vz {

namespace {

std::vector<std::string> split_ws(std::string_view line) {
  std::vector<std::string> out;
  std::size_t i = 0;
  while (i < line.size()) {
    while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
    const std::size_t start = i;
    while (i < line.size() && line[i] != ' ' && line[i] != '\t') ++i;
    if (i > start) out.emplace_back(line.substr(start, i - start));
  }
  return out;
}

bool starts_with(std::string_view s, std::string_view prefix) {
  return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
}

bool is_number(const std::string& s) {
  if (s.empty()) return false;
  std::size_t i = s.front() == '-' ? 1 : 0;
  if (i >= s.size()) return false;
  for (; i < s.size(); ++i) {
    if (s[i] < '0' || s[i] > '9') return false;
  }
  return true;
}

bool parse_int(std::string_view s, int* out) {
  if (s.empty()) return false;
  const bool negative = s.front() == '-';
  std::size_t i = negative ? 1 : 0;
  if (i >= s.size()) return false;
  int value = 0;
  for (; i < s.size(); ++i) {
    if (s[i] < '0' || s[i] > '9') return false;
    value = value * 10 + (s[i] - '0');
  }
  *out = negative ? -value : value;
  return true;
}

std::string join(const std::vector<std::string>& parts, std::size_t from) {
  std::string out;
  for (std::size_t i = from; i < parts.size(); ++i) {
    if (!out.empty()) out += ' ';
    out += parts[i];
  }
  return out;
}

std::string trim(std::string_view s) {
  std::size_t b = 0, e = s.size();
  while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r')) ++b;
  while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r')) --e;
  return std::string(s.substr(b, e - b));
}

std::vector<std::string> split_segments(std::string_view text) {
  std::vector<std::string> out;
  std::size_t start = 0;
  while (true) {
    const std::size_t pos = text.find("&&", start);
    std::string piece = std::string(text.substr(start, pos == std::string_view::npos
                                                           ? std::string_view::npos
                                                           : pos - start));
    const std::size_t b = piece.find_first_not_of(" \t");
    if (b != std::string::npos) piece.erase(0, b);
    if (!piece.empty()) out.push_back(piece);
    if (pos == std::string_view::npos) break;
    start = pos + 2;
  }
  if (out.empty()) out.push_back(std::string(text));
  return out;
}

}  // namespace

const char* op_name(Op op) {
  switch (op) {
    case Op::Nop: return "nop";
    case Op::Say: return "say";
    case Op::Bg: return "bg";
    case Op::Show: return "show";
    case Op::Hide: return "hide";
    case Op::Music: return "music";
    case Op::Sound: return "sound";
    case Op::Effect: return "effect";
    case Op::Choosing: return "choosing";
    case Op::Choose: return "choose";
    case Op::Hint: return "hint";
    case Op::Jump: return "jump";
    case Op::Label: return "label";
    case Op::If: return "if";
    case Op::Else: return "else";
    case Op::AddFlag: return "addflag";
    case Op::AddGood: return "addgoodpoint";
    case Op::TheEnd: return "theend";
    case Op::Achievement: return "achievement";
    case Op::Stop: return "stop";
    case Op::Animation: return "animation";
  }
  return "?";
}

int Program::errors() const {
  int n = 0;
  for (const auto& d : diagnostics) n += d.error ? 1 : 0;
  return n;
}

int Program::warnings() const {
  int n = 0;
  for (const auto& d : diagnostics) n += d.error ? 0 : 1;
  return n;
}

Program Program::parse(std::string_view text, std::string sourceName) {
  Program p;
  p.source_name = std::move(sourceName);
  if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
      static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF) {
    text.remove_prefix(3);  // UTF-8 BOM from the Unity text asset
  }

  int lineNo = 0;
  std::size_t pos = 0;
  while (pos <= text.size()) {
    std::size_t end = text.find('\n', pos);
    if (end == std::string_view::npos) end = text.size();
    std::string_view raw = text.substr(pos, end - pos);
    ++lineNo;
    pos = end + 1;

    if (!raw.empty() && raw.back() == '\r') raw.remove_suffix(1);
    const std::string trimmed = trim(raw);
    if (trimmed.empty()) continue;
    if (starts_with(trimmed, "//")) continue;
    if (trimmed[0] == '/') continue;

    Instruction ins;
    ins.line = lineNo;

    if (trimmed[0] == '@') {
      const auto tokens = split_ws(trimmed);
      const std::string& cmd = tokens.front();
      auto need = [&](std::size_t n, const char* usage) {
        if (tokens.size() < n) {
          p.diagnostics.push_back({true, lineNo, std::string("usage: ") + usage});
          return false;
        }
        return true;
      };
      if (cmd == "@bg") {
        ins.op = Op::Bg;
        if (need(2, "@bg <image>")) ins.a = tokens[1];
      } else if (cmd == "@show") {
        ins.op = Op::Show;
        if (need(4, "@show <character> <pose> <expression>")) {
          ins.a = tokens[1];
          ins.b = tokens[2];
          ins.c = tokens[3];
        }
      } else if (cmd == "@hide") {
        ins.op = Op::Hide;
        if (need(2, "@hide <character>")) ins.a = tokens[1];
      } else if (cmd == "@music") {
        ins.op = Op::Music;
        if (need(2, "@music <track>")) ins.a = tokens[1];
      } else if (cmd == "@sound") {
        ins.op = Op::Sound;
        if (need(2, "@sound <clip>")) ins.a = tokens[1];
      } else if (cmd == "@effect") {
        ins.op = Op::Effect;
        if (need(2, "@effect <kind> [param]")) {
          ins.a = tokens[1];
          ins.b = tokens.size() > 2 ? tokens[2] : "";
        }
      } else if (cmd == "@choosing") {
        ins.op = Op::Choosing;
        if (need(3, "@choosing <count> <thresholds...> <labels...>")) {
          // Be tolerant: the English translation has a stray token here.
          std::size_t idx = 1;
          while (idx < tokens.size() && !is_number(tokens[idx])) ++idx;
          int count = 0;
          if (idx >= tokens.size() || !parse_int(tokens[idx], &count) || count < 1 || count > 3) {
            p.diagnostics.push_back({true, lineNo, "@choosing count must be 1..3"});
            count = 1;
          } else {
            ++idx;
          }
          ins.a = std::to_string(count);
          for (int i = 0; i < count; ++i) {
            if (idx < tokens.size() && is_number(tokens[idx])) {
              ins.args.push_back(tokens[idx++]);
            } else {
              ins.args.push_back("0");
            }
          }
          for (int i = 0; i < count; ++i) {
            while (idx < tokens.size() && is_number(tokens[idx])) ++idx;  // skip extra numbers
            if (idx < tokens.size()) {
              ins.segments.push_back(tokens[idx++]);
            } else {
              ins.segments.push_back("?");
              p.diagnostics.push_back({true, lineNo, "@choosing is missing label " + std::to_string(i + 1)});
            }
          }
        }
      } else if (cmd == "@choose") {
        ins.op = Op::Choose;
        if (need(2, "@choose <number>")) ins.a = tokens[1];
      } else if (cmd == "@hint") {
        ins.op = Op::Hint;
        if (need(3, "@hint <number> <text>")) {
          ins.a = tokens[1];
          ins.b = join(tokens, 2);
        }
      } else if (cmd == "@jump") {
        ins.op = Op::Jump;
        ins.a = tokens.size() > 1 ? tokens[1] : "";
      } else if (cmd == "@metka") {
        ins.op = Op::Label;
        ins.a = tokens.size() > 1 ? tokens[1] : "";
      } else if (cmd == "@if") {
        ins.op = Op::If;
        if (need(2, "@if <flag>")) ins.a = tokens[1];
      } else if (cmd == "@else") {
        ins.op = Op::Else;
      } else if (cmd == "@addflag") {
        ins.op = Op::AddFlag;
        if (need(2, "@addflag <FLAG>")) ins.a = tokens[1];
      } else if (cmd == "@addgoodpoint" || cmd == "@addGoodPoint") {
        ins.op = Op::AddGood;
      } else if (cmd.rfind("@theend", 0) == 0) {
        ins.op = Op::TheEnd;
        std::string suffix = cmd.substr(7);
        if (!suffix.empty() && std::all_of(suffix.begin(), suffix.end(),
                                           [](unsigned char c) { return std::isdigit(c) != 0; })) {
          ins.a = suffix;
        } else if (tokens.size() > 1) {
          ins.a = tokens[1];
        } else {
          p.diagnostics.push_back({true, lineNo, "@theend requires an ending number"});
        }
      } else if (cmd == "@achievement") {
        ins.op = Op::Achievement;
        if (need(2, "@achievement <id>")) ins.a = tokens[1];
      } else if (cmd == "@stop") {
        ins.op = Op::Stop;
        p.diagnostics.push_back({false, lineNo, "@stop is legacy and treated as a no-op"});
      } else if (cmd == "@animation" || cmd == "@Animation") {
        ins.op = Op::Animation;
        p.diagnostics.push_back({false, lineNo, "legacy @Animation command ignored"});
      } else {
        ins.op = Op::Nop;
        p.diagnostics.push_back({false, lineNo, "unknown command: " + cmd});
      }
      p.code.push_back(std::move(ins));
      continue;
    }

    std::size_t sep = trimmed.find("::");
    std::size_t sepLen = 2;
    if (sep == std::string::npos) {
      // Tolerate "name: text" / "name, text" and narration lines without a speaker.
      bool handled = false;
      for (const char c : {':', ','}) {
        const std::size_t pos = trimmed.find(c);
        if (pos != std::string::npos && pos > 0 && pos < 24) {
          const std::string head = trim(std::string_view(trimmed).substr(0, pos));
          const bool looksLikeName = !head.empty() &&
              std::all_of(head.begin(), head.end(), [](unsigned char ch) {
                return std::isalpha(ch) != 0 || ch == '_' || ch == '?' || ch == ' ';
              });
          if (looksLikeName) {
            sep = pos;
            sepLen = 1;
            handled = true;
            p.diagnostics.push_back({false, lineNo, "separator should be \"::\""});
            break;
          }
        }
      }
      if (!handled) {
        sep = 0;
        sepLen = 0;
        p.diagnostics.push_back({false, lineNo, "narration line without speaker"});
      }
    }
    ins.op = Op::Say;
    if (sepLen == 0) {
      ins.a.clear();
      ins.b = trimmed;
    } else {
      ins.a = trim(std::string_view(trimmed).substr(0, sep));
      ins.b = trim(std::string_view(trimmed).substr(sep + sepLen));
    }
    if (ins.b.empty()) {
      p.diagnostics.push_back({true, lineNo, "empty dialogue text"});
      continue;
    }
    if (trimmed.find('\t') != std::string::npos) {
      p.diagnostics.push_back({false, lineNo, "tab character in dialogue (legacy parser choked on those)"});
    }
    ins.segments = split_segments(ins.b);
    p.code.push_back(std::move(ins));
  }

  // Pass 1: labels.
  std::vector<std::pair<int, std::string>> labelOrder;
  for (std::size_t i = 0; i < p.code.size(); ++i) {
    if (p.code[i].op != Op::Label) continue;
    const std::string& name = p.code[i].a;
    labelOrder.emplace_back(static_cast<int>(i), name);
    if (!name.empty()) {
      if (p.labels.count(name)) {
        p.diagnostics.push_back({true, p.code[i].line, "duplicate label: " + name});
      } else {
        p.labels[name] = static_cast<int>(i);
      }
    }
  }

  auto next_label_after = [&](int pc) {
    for (std::size_t i = static_cast<std::size_t>(pc) + 1; i < p.code.size(); ++i) {
      if (p.code[i].op == Op::Label) return static_cast<int>(i);
    }
    return -1;
  };

  // Pass 2: control flow.
  for (std::size_t i = 0; i < p.code.size(); ++i) {
    Instruction& ins = p.code[i];
    const int pc = static_cast<int>(i);
    if (ins.op == Op::Jump) {
      if (!ins.a.empty()) {
        auto it = p.labels.find(ins.a);
        if (it == p.labels.end()) {
          p.diagnostics.push_back({true, ins.line, "jump to unknown label: " + ins.a});
        } else {
          ins.target = it->second;
        }
      } else {
        ins.target = next_label_after(pc);
        if (ins.target < 0) {
          p.diagnostics.push_back({true, ins.line, "jump without target and no @metka after it"});
        }
      }
    } else if (ins.op == Op::If) {
      int elsePc = -1;
      for (std::size_t j = i + 1; j < p.code.size(); ++j) {
        if (p.code[j].op == Op::Label) break;
        if (p.code[j].op == Op::Else) {
          elsePc = static_cast<int>(j);
          break;
        }
      }
      if (elsePc < 0) {
        p.diagnostics.push_back({true, ins.line, "@if without @else"});
        ins.target = next_label_after(pc);
      } else {
        ins.target = elsePc + 1;
      }
    } else if (ins.op == Op::Choosing) {
      int count = 0;
      if (!parse_int(ins.a, &count) || count < 1 || count > 3) count = 1;
      ins.targets.assign(3, -1);
      std::map<int, int> local;
      for (std::size_t j = i + 1; j < p.code.size(); ++j) {
        if (p.code[j].op == Op::Choosing) break;
        if (p.code[j].op == Op::Choose) {
          int n = 0;
          if (parse_int(p.code[j].a, &n) && n >= 1 && n <= 3 && !local.count(n)) {
            local[n] = static_cast<int>(j);
          }
        }
      }
      for (int k = 1; k <= count; ++k) {
        auto it = local.find(k);
        if (it == local.end()) {
          p.diagnostics.push_back({true, ins.line, "no @choose " + std::to_string(k) + " for this @choosing"});
        } else {
          ins.targets[k - 1] = it->second;
        }
      }
    }
  }

  for (const auto& [pc, name] : labelOrder) {
    (void)pc;
    if (name.empty()) continue;
    bool used = false;
    for (const auto& ins : p.code) {
      if ((ins.op == Op::Jump || ins.op == Op::If) && ins.target == pc) used = true;
    }
    (void)used;
  }

  return p;
}

int Program::check_assets(const AssetChecker& checker, std::vector<Diagnostic>* issues) const {
  int count = 0;
  for (const auto& ins : code) {
    std::string why;
    if (!checker(ins, why)) {
      ++count;
      if (issues) issues->push_back({false, ins.line, why});
    }
  }
  return count;
}

std::string Program::stats() const {
  int says = 0, chars = 0, choices = 0, jumps = 0, labels = 0;
  for (const auto& ins : code) {
    if (ins.op == Op::Say) {
      ++says;
      chars += static_cast<int>(ins.b.size());
    } else if (ins.op == Op::Choosing) {
      ++choices;
    } else if (ins.op == Op::Jump) {
      ++jumps;
    } else if (ins.op == Op::Label) {
      ++labels;
    }
  }
  std::ostringstream ss;
  ss << "instructions: " << code.size() << "\n"
     << "dialogue lines: " << says << "\n"
     << "characters: " << chars << "\n"
     << "choices: " << choices << "\n"
     << "jumps: " << jumps << "\n"
     << "labels: " << labels << "\n"
     << "errors: " << errors() << ", warnings: " << warnings();
  return ss.str();
}

}  // namespace vz
