// uses-cert: stamp-file GOLD 5ED9-EC3A-BEBD-1B70
/// @file
/// Query of the master volume the chip holds. It writes nothing.
#pragma once

#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// Volume of each master channel, in dB.
// uses-cert: stamp GOLD 863A-1762-A7B8-52B7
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
