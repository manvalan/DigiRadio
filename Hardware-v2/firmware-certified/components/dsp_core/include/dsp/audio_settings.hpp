// uses-cert: stamp-file GOLD 6591-2C6E-504A-5360
/// @file
/// Volume, mute and source as the chip holds them. It writes nothing.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// What the listener can choose.
enum class SourceIndex : std::uint8_t { Radio, Bluetooth, Beep, Esp32 };

/// What the listener gets.
// uses-cert: stamp GOLD FC64-7FBC-2FD2-93FE
struct AudioSettings {
    /// Master volume, the lower of the two channels.
    double volumeDb;
    /// True only when both source mute cells are closed.
    bool muted;
    /// The input heard, or the beep.
    SourceIndex source;
};

/// Reads the volume, mute, beep gate and input volume cells. The source is
/// the beep while its gate is open, else the input open the widest. A bus
/// error is passed on; an implausible volume or no open input is Unhealthy.
[[nodiscard]] std::expected<AudioSettings, DspError> readAudioSettings(
    IAdauBus& bus);

}  // namespace dsp
