// uses-cert: stamp-file GOLD 3921-661D-D88B-0228
/// @file
/// The enhancement levels the chip holds. It writes nothing.
#pragma once

#include <expected>
#include <optional>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/enhance_level.hpp"

namespace dsp {

/// Depth of the stereo spread and of the bass boost.
// uses-cert: stamp GOLD 0F8A-9607-CE4B-5633
struct EnhancementLevels {
    /// Stereo spread.
    EnhanceLevel stereo;
    /// Bass boost.
    EnhanceLevel bass;
    /// Why a chosen level may not be on the chip; nothing while the last
    /// write of every effect was done. The reader leaves it empty.
    std::optional<DspError> staleCause{};
};

/// Reads the spread level and the last point of the left bass curve. A bus
/// error is passed on; a word no level gives is Unhealthy.
[[nodiscard]] std::expected<EnhancementLevels, DspError> readEnhancements(
    IAdauBus& bus);

}  // namespace dsp
