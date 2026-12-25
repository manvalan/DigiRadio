// uses-cert: stamp-file GOLD D6F9-0145-D4A1-641C
/// @file
/// Stored form of a preset of the user. The layout of the payload is in
/// dsp/preset_record_constants.hpp.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

#include "dsp/eq_preset.hpp"
#include "dsp/record_frame.hpp"

namespace dsp {

/// Turns a preset, or a cleared slot, into the bytes that are stored.
// uses-cert: stamp GOLD 0444-24C8-2BC0-6F4B
struct PresetRecord {
    /// The record of the preset.
    [[nodiscard]] static std::vector<std::uint8_t> encode(
        const EqPreset& preset);

    /// The record of a cleared slot.
    [[nodiscard]] static std::vector<std::uint8_t> empty();

    /// The preset of the record, nothing for a cleared one, or why the
    /// bytes are refused.
    [[nodiscard]] static std::expected<std::optional<EqPreset>, RecordError>
    decode(std::span<const std::uint8_t> bytes);
};

}  // namespace dsp
