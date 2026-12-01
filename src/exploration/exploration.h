#pragma once

#include <memory>
#include <string>

#include "engine/app.h"
#include "engine/assets.h"
#include "engine/text.h"

namespace vz {

class Audio;

class Exploration {
 public:
  Exploration(App&, Assets&, TextRenderer&, Audio&, int width, int height, bool pixelUi);
  ~Exploration();
  bool init(const std::string& spawn);
  bool self_test_mansion_walk(const std::string& screenshots = {});
  bool self_test_mari_wing(const std::string& screenshots = {});
  bool self_test_strike();
  void update(float dt);
  void draw();
  bool quit() const;

 private:
  struct Impl;
  std::unique_ptr<Impl> p_;
};

}  // namespace vz
