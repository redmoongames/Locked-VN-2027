#pragma once
#include "engine/app.h"
#include "engine/assets.h"
#include "engine/text.h"
#include <memory>
#include <string>
namespace vz {
class Audio;
class Exploration {
 public:
  Exploration(App&, Assets&, TextRenderer&, Audio&, int nativeWidth = 480, int nativeHeight = 270,
              int outputDivisor = 1, bool snapOutputGrid = false, bool pixelUi = false);
  ~Exploration();
  bool init(const std::string& room = "mansion_480_entry", const std::string& spawn = "start");
  bool self_test();
  bool self_test_v2();
  bool self_test_v3();
  bool self_test_v4();
  bool self_test_comparison();
  bool self_test_essentials();
  bool self_test_dialogue(const std::string& shot = {});
  bool self_test_mansion_walk(const std::string& screenshots = {});
  bool self_test_hoshi_repairs(const std::string& screenshots = {});
  bool self_test_mari_wing(const std::string& screenshots = {});
  bool self_test_mari_dialogue();
  bool self_test_furniture();
  bool self_test_strike();
  void update(float dt);
  void draw();
  bool quit() const;
 private:
  struct Impl;
  std::unique_ptr<Impl> p_;
};
}
