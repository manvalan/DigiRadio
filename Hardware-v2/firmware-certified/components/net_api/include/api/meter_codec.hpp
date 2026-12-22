// uses-cert: stamp-file GOLD E978-AA16-2C71-93C5
/// @file
/// Bodies of the levels and meters routes.
#pragma once

#include <string>

#include "api/level_meters.hpp"

namespace api {

/// The six levels, printed as the legacy firmware printed them.
[[nodiscard]] std::string serializeLevels(const AudioLevelsView& levels);

/// The pairs of the meters and the bands, one decimal each.
[[nodiscard]] std::string serializeVu(const DspVuView& vu);

}  // namespace api
