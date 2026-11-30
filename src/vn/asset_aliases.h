#pragma once

#include <string>

namespace vz {

// A handful of clips referenced by the original script were renamed during
// production or never shipped at all. Mapping them keeps the script untouched
// while still resolving to the closest existing asset.
inline std::string canonical_asset_name(std::string name) {
  if (name == "bar") return "Bar";
  if (name == "Fast-Step" || name == "Fast") return "Fast_Step";
  if (name == "hoshitheme") return "Hoshi";
  if (name == "fobiatheme") return "Bar_Glitched";
  if (name == "Saghoria") return "Void";
  if (name == "Fobia" || name == "scary" || name == "scarry") return "Scarry_Dream";
  return name;
}

}  // namespace vz
