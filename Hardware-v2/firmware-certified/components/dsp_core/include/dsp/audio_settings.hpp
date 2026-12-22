// uses-cert: stamp-file GOLD 3D19-9502-3FBD-EB12
/// @file
/// Volume, mute and source as the chip holds them. It writes nothing.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// Inputs of the source selector, in the order of its index.
enum class SourceIndex : std::uint8_t { Radio, Bluetooth, Beep, Esp32 };

/// What the listener gets.
// uses-cert: stamp GOLD A8D3-3924-5499-DCF0
struct AudioSettings {
    /// Master volume, the lower of the two channels.
    double volumeDb;
    /// True only when both source mute cells are closed.
    bool muted;
    /// Input routed by the selector.
    SourceIndex source;
};

/// Reads the volume, mute and selector cells. A bus error is passed on; an
/// implausible volume or an index that names no source is Unhealthy.
[[nodiscard]] std::expected<AudioSettings, DspError> readAudioSettings(
    IAdauBus& bus);

}  // namespace dsp
