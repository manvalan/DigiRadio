// uses-cert: stamp-file GOLD DBD9-3F52-89BE-F3F9
/// @file
/// Volume, mute and source as the chip holds them. It writes nothing.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// What the listener can choose.
enum class SourceIndex : std::uint8_t { Radio, Bluetooth, Beep, Esp32 };

/// What the listener gets.
// uses-cert: stamp GOLD 0F74-D327-FEA0-25F2
struct AudioSettings {
    /// Master volume, the lower of the two channels.
    double volumeDb;
    /// True only when both source mute cells are closed.
    bool muted;
    /// The input heard, or the beep; none with every input closed.
    std::optional<SourceIndex> source;
};

/// Reads the volume, mute, beep gate and input volume cells. The source is
/// the beep while its gate is open, else the input open the widest, none
/// with every input closed. A bus error is passed on; an implausible volume
/// is Unhealthy.
[[nodiscard]] std::expected<AudioSettings, DspError> readAudioSettings(
    IAdauBus& bus);

}  // namespace dsp
