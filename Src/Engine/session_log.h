#pragma once

#include <SDL3/SDL.h>

#include <fstream>
#include <mutex>
#include <string>
#include <vector>

namespace vz {

class SessionLog {
 public:
  struct Line {
    std::string text;
    SDL_LogPriority priority;
  };

  SessionLog();
  ~SessionLog();
  bool open_file(const std::string& path);
  const std::string& path() const { return path_; }
  std::vector<Line> page(std::size_t count, std::size_t& offset) const;

 private:
  static void SDLCALL receive(void* context, int category, SDL_LogPriority priority, const char* message);

  SDL_LogOutputFunction previous_ = nullptr;
  void* previousContext_ = nullptr;
  mutable std::mutex mutex_;
  std::vector<Line> lines_;
  std::ofstream file_;
  std::string path_;
};

}  // namespace vz
