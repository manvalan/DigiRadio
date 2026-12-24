// uses-cert: stamp-file GOLD B802-7004-BCF4-D7D4
/// @file
/// A volume in the stored formats: tenths of a decibel in a signed 16 bit
/// number, low byte first. Older formats held whole decibels in one signed
/// byte.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "core/unit_ranges.hpp"

namespace svc {

/// Appends the two bytes of the volume.
void appendVolume(std::vector<std::uint8_t>& out, core::VolumeLevel volume);

/// The volume of the two bytes at offset, or nothing when it is outside
/// the range. The caller guarantees that both bytes are there.
[[nodiscard]] std::optional<core::VolumeLevel> readVolume(
    std::span<const std::uint8_t> bytes, std::size_t offset);

/// The bytes with the whole-decibel byte at offset replaced by the two
/// bytes of the same level, so that one reader serves old and new formats.
/// The caller guarantees that the byte is there.
[[nodiscard]] std::vector<std::uint8_t> withWideVolume(
    std::span<const std::uint8_t> bytes, std::size_t offset);

}  // namespace svc
