// uses-cert: stamp-file GOLD 150E-03E1-FE2C-7910
/// @file
/// The two records that can hold the crystal calibration: the NVS one of
/// this firmware and the legacy v2 one of the EEPROM U1.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "radio/crystal_constants.hpp"
#include "radio/crystal_types.hpp"

namespace radio {

/// What was found in a record.
enum class RecordState : std::uint8_t {
    /// The record holds usable values.
    Valid,
    /// Nothing was ever written.
    Absent,
    /// Something is there but it cannot be trusted.
    Corrupt,
    /// The memory could not be read.
    Unreadable,
};

/// The outcome of reading a record: values only when it is Valid.
// uses-cert: stamp GOLD 4D27-1319-4F56-7F80
class RecordRead {
public:
    /// A valid record with these values.
    [[nodiscard]] static RecordRead valid(const PowerUpParams& params) noexcept;

    /// A record with no usable values; the state says why. Valid is not a
    /// reason: it reads as Corrupt.
    [[nodiscard]] static RecordRead failed(RecordState state) noexcept;

    /// What was found.
    [[nodiscard]] RecordState state() const noexcept;

    /// The values, when the record is Valid.
    [[nodiscard]] std::optional<PowerUpParams> params() const noexcept;

private:
    RecordRead(RecordState state,
               std::optional<PowerUpParams> params) noexcept;

    RecordState state_;
    std::optional<PowerUpParams> params_;
};

/// The NVS record as bytes.
using XtalRecordBytes = std::array<std::uint8_t, kXtalRecordBytes>;

/// The NVS record of these values, with version and CRC.
[[nodiscard]] XtalRecordBytes encodeXtalRecord(
    const PowerUpParams& params) noexcept;

/// Reads an NVS record. Corrupt for a wrong length, version or CRC, and for
/// a value outside its range.
[[nodiscard]] RecordRead decodeXtalRecord(
    std::span<const std::uint8_t> bytes) noexcept;

/// Reads the legacy record of the EEPROM. Absent when the memory is erased,
/// Corrupt for a value outside its range.
[[nodiscard]] RecordRead decodeLegacyXtal(
    std::span<const std::uint8_t, kLegacyXtalBytes> bytes) noexcept;

}  // namespace radio
