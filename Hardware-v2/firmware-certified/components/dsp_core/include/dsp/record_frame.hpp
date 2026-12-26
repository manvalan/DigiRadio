// uses-cert: stamp-file GOLD 42D0-246F-70B6-1EBF
/// @file
/// The frame every stored sound record has, and the tables that give each
/// stored choice a byte of its own. Pure functions.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

#include "dsp/record_constants.hpp"

namespace dsp {

/// Why stored bytes are not a record.
enum class RecordError : std::uint8_t {
    /// Damaged, cut, or holding a value out of its range.
    Corrupt,
    /// Written by a newer firmware.
    NewerVersion,
};

/// A record of that kind with no payload yet, to append it to.
[[nodiscard]] std::vector<std::uint8_t> openRecord(SoundRecordKind kind);

/// The record closed by its CRC-32.
[[nodiscard]] std::vector<std::uint8_t> sealedRecord(
    std::vector<std::uint8_t> record);

/// The payload of a whole record of that kind. The CRC-32 is checked first:
/// only undamaged bytes can say that they are newer.
[[nodiscard]] std::expected<std::span<const std::uint8_t>, RecordError>
payloadOf(std::span<const std::uint8_t> record, SoundRecordKind kind);

/// The byte that stands for a choice: its place in the table. The table
/// holds every choice, and its order is part of the stored format.
template <typename Choice, std::size_t N>
// uses-cert: stamp GOLD D450-6794-1434-F1CD
[[nodiscard]] std::uint8_t byteOf(const std::array<Choice, N>& table,
                                  const Choice& choice)
{
    return static_cast<std::uint8_t>(
        std::ranges::find(table, choice) - table.begin());
}

/// The choice a stored byte stands for, or nothing.
template <typename Choice, std::size_t N>
// uses-cert: stamp GOLD F08C-13C3-2E70-E883
[[nodiscard]] std::optional<Choice> choiceAt(
    const std::array<Choice, N>& table, std::uint8_t byte)
{
    if (byte >= table.size()) {
        return std::nullopt;
    }
    return table[byte];
}

}  // namespace dsp
