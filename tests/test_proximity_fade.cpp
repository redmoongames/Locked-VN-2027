#include "exploration/proximity_fade.h"
#include <cmath>
#include <limits>
int main() {
  using vz::proximityOpacity;
  if (proximityOpacity(0,24,72)!=0 || proximityOpacity(24,24,72)!=0) return 1;
  if (std::abs(proximityOpacity(48,24,72)-0.5f)>0.001f) return 2;
  if (proximityOpacity(72,24,72)!=1 || proximityOpacity(100,24,72)!=1) return 3;
  if (proximityOpacity(40,72,24)!=1 || proximityOpacity(std::numeric_limits<float>::quiet_NaN(),24,72)!=1) return 4;
  return 0;
}
