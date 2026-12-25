// uses-cert: stamp-file GOLD AD9B-6C69-AECA-0132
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
// uses-cert: stamp GOLD 6432-CCC5-9FE5-E737
struct PresetRecord {
    /// The record of the preset.
    [[nodiscard]] static std::vector<std::uint8_t> encode(
        const EqPreset& preset);

    /// The record of a cleared slot.
    [[nodiscard]] static std::vector<std::uint8_t> empty();

    /// Appends the bands of the curve, for a record that holds them.
    static void appendBands(std::vector<std::uint8_t>& out,
                            const EqCurve& curve);

    /// The curve of stored bands, or nothing when their length or one of
    /// their values is refused.
    [[nodiscard]] static std::optional<EqCurve> fromBands(
        std::span<const std::uint8_t> bands);

    /// The preset of the record, nothing for a cleared one, or why the
    /// bytes are refused.
    [[nodiscard]] static std::expected<std::optional<EqPreset>, RecordError>
    decode(std::span<const std::uint8_t> bytes);
};

}  // namespace dsp
