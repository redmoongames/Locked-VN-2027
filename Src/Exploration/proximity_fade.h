#pragma once
#include <algorithm>
#include <cmath>

namespace vz {
// 0 beside the player, 1 outside the fade radius. Invalid ranges disable it.
inline float proximityOpacity(float distance, float nearDistance, float farDistance) {
  if (!std::isfinite(distance) || !std::isfinite(nearDistance) ||
      !std::isfinite(farDistance) || nearDistance < 0 || farDistance <= nearDistance) return 1.f;
  return std::clamp((distance-nearDistance)/(farDistance-nearDistance), 0.f, 1.f);
}
}
