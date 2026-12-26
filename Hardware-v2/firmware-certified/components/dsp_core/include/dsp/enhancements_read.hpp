// uses-cert: stamp-file GOLD A135-0D7F-7894-01CE
/// @file
/// The enhancement levels the chip holds. It writes nothing.
#pragma once

#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/enhance_level.hpp"

namespace dsp {

/// Depth of the stereo spread and of the bass boost.
// uses-cert: stamp GOLD 7CCA-69C3-234F-7FA1
struct EnhancementLevels {
    /// Stereo spread.
    EnhanceLevel stereo;
    /// Bass boost.
    EnhanceLevel bass;
};

/// A section the program goes around is at level 0, whatever its cells
/// hold. Else reads the spread level and the last point of the curve. A bus
/// error is passed on; a word no level gives is Unhealthy.
[[nodiscard]] std::expected<EnhancementLevels, DspError> readEnhancements(
    IAdauBus& bus);

}  // namespace dsp
