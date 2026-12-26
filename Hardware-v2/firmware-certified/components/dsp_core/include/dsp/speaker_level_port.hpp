// uses-cert: stamp-file GOLD 7F48-0CF3-C10E-F2E1
/// @file
/// Port to the one owner of the volume of the Bluetooth speaker.
#pragma once

#include <expected>

#include "core/unit_ranges.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp::mixer {

/// The volume of the speaker: the one the app already sets. Its owner ramps
/// it, keeps the loudness with it and remembers it.
// uses-cert: stamp GOLD 39E9-9E3A-6C9F-389B
class ISpeakerLevel {
public:
    /// Lets the concrete owner release its resources.
    virtual ~ISpeakerLevel() = default;

    /// Takes the speaker to that volume.
    [[nodiscard]] virtual std::expected<void, DspError> set(
        core::VolumeLevel level) = 0;
};

}  // namespace dsp::mixer
