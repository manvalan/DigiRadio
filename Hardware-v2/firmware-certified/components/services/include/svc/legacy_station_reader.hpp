// uses-cert: stamp-file GOLD 66BF-F12C-FEA0-790D
/// @file
/// One stored station turned into a station of this firmware.
#pragma once

#include <optional>
#include <string_view>

#include "svc/station.hpp"

namespace svc {

/// The station of the legacy object, or nothing when the rules refuse it.
[[nodiscard]] std::optional<Station> readLegacyStation(
    std::string_view object);

}  // namespace svc
