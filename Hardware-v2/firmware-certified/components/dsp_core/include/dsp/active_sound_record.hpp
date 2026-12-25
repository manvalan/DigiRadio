// uses-cert: stamp-file GOLD 7C69-1CB2-2F09-46A8
/// @file
/// Stored form of the active sound state. The layout of the payload is in
/// dsp/active_sound_record_constants.hpp.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "dsp/active_sound_state.hpp"
#include "dsp/record_frame.hpp"

namespace dsp {

/// Turns the active state into the bytes that are stored.
// uses-cert: stamp GOLD 4167-127F-23BA-7476
struct ActiveSoundRecord {
    /// The record of the state.
    [[nodiscard]] static std::vector<std::uint8_t> encode(
        const ActiveSoundState& state);

    /// The state of the record, or why the bytes are refused.
    [[nodiscard]] static std::expected<ActiveSoundState, RecordError> decode(
        std::span<const std::uint8_t> bytes);
};

}  // namespace dsp
