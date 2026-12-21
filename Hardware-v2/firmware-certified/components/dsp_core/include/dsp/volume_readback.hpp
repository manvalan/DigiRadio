// uses-cert: stamp-file GOLD FB9F-33C5-5046-666F
/// @file
/// Query of the master volume the chip holds. It writes nothing.
#pragma once

#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// Volume of each master channel, in dB.
// uses-cert: stamp GOLD 0E7A-0C20-C21D-E4A0
struct ChannelLevels {
    /// Left channel.
    double leftDb;
    /// Right channel.
    double rightDb;
};

/// Reads both master volume cells. Silence and anything under kMinVolumeDb
/// give kSilenceVolumeDb. A floating line (all bits set) or a level above
/// kMaxVolumeDb is Unhealthy; a bus error is passed on.
[[nodiscard]] std::expected<ChannelLevels, DspError> readMasterVolume(
    IAdauBus& bus);

}  // namespace dsp
