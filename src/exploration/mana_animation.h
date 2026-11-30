#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace vz {
// Select from an editable sequence while preserving the total walk-cycle duration.
inline int manaWalkFrame(const std::vector<int>& frames, float elapsed, float cycle) {
  if(frames.empty() || !std::isfinite(cycle) || cycle<=0 || !std::isfinite(elapsed))return 0;
  const float phase=std::fmod(std::max(0.f,elapsed),cycle)/cycle;
  const auto index=std::min(static_cast<size_t>(phase*frames.size()),frames.size()-1);
  return frames[index];
}
} // namespace vz
