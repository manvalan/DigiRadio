// uses-cert: stamp-file GOLD 2B53-D3A9-EED6-970D
/// @file
/// The enhancement levels the chip holds. It writes nothing.
#pragma once

#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/enhance_level.hpp"

namespace dsp {

/// Depth of the stereo spread and of the bass boost.
// uses-cert: stamp GOLD 8967-622D-EFE3-513D
struct EnhancementLevels {
    /// Stereo spread.
    EnhanceLevel stereo;
    /// Bass boost.
    EnhanceLevel bass;
};

/// Reads the spread level and the last point of the left bass curve. A bus
/// error is passed on; a word no level gives is Unhealthy.
[[nodiscard]] std::expected<EnhancementLevels, DspError> readEnhancements(
    IAdauBus& bus);

}  // namespace dsp
