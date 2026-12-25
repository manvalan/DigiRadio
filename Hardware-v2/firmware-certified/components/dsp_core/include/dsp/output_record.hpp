// uses-cert: stamp-file GOLD 0EBD-715B-DB1E-2989
/// @file
/// The stored record of what one output keeps.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

#include "dsp/output_settings.hpp"
#include "dsp/record_frame.hpp"

namespace dsp {

/// The numbers are kept as their own bits, so that they read back as given.
// uses-cert: stamp GOLD 4014-60F6-649D-D022
struct OutputRecord {
    /// The bytes of a record that holds the settings.
    [[nodiscard]] static std::vector<std::uint8_t> encode(
        const OutputSettings& settings);

    /// The bytes of a record that holds nothing.
    [[nodiscard]] static std::vector<std::uint8_t> empty();

    /// The settings, nothing for an empty record, or why the bytes are not
    /// taken.
    [[nodiscard]] static std::expected<std::optional<OutputSettings>,
                                       RecordError>
    decode(std::span<const std::uint8_t> bytes);
};

}  // namespace dsp
