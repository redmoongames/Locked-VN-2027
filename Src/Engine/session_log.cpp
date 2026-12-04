#include "Engine/session_log.h"

#include <algorithm>
#include <string_view>

#include "Engine/location_paths.h"

namespace vz {

SessionLog::SessionLog() {
  SDL_GetLogOutputFunction(&previous_, &previousContext_);
  SDL_SetLogOutputFunction(receive, this);
}

SessionLog::~SessionLog() {
  SDL_SetLogOutputFunction(previous_, previousContext_);
}

bool SessionLog::open_file(const std::string& path) {
  if (path.empty()) return false;
  std::lock_guard lock(mutex_);
  file_.open(location_paths::from_utf8(path), std::ios::out | std::ios::trunc);
  if (!file_) return false;
  path_ = path;
  for (const auto& line : lines_) file_ << line.text << '\n';
  file_.flush();
  return bool(file_);
}

std::vector<SessionLog::Line> SessionLog::page(std::size_t count, std::size_t& offset) const {
  std::lock_guard lock(mutex_);
  const auto visible = std::min(count, lines_.size());
  offset = std::min(offset, lines_.size() - visible);
  const auto end = lines_.end() - offset;
  return {end - visible, end};
}

void SDLCALL SessionLog::receive(void* context, int category, SDL_LogPriority priority, const char* message) {
  auto& log = *static_cast<SessionLog*>(context);
  {
    std::lock_guard lock(log.mutex_);
    const std::string prefix = '[' + std::to_string(SDL_GetTicks()) + " ms] " +
        (priority >= SDL_LOG_PRIORITY_ERROR ? "ERROR " : priority == SDL_LOG_PRIORITY_WARN ? "WARN  " : "      ");
    std::string_view remaining(message);
    while (true) {
      const auto newline = remaining.find('\n');
      auto line = remaining.substr(0, newline);
      if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
      log.lines_.push_back({prefix + std::string(line), priority});
      if (log.file_) log.file_ << log.lines_.back().text << '\n';
      if (newline == std::string_view::npos) break;
      remaining.remove_prefix(newline + 1);
    }
    if (log.file_) log.file_.flush();
  }
  if (log.previous_) log.previous_(log.previousContext_, category, priority, message);
}

}  // namespace vz
