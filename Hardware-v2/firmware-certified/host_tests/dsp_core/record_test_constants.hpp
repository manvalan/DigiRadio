// uses-cert: stamp-file GOLD 473F-FD2D-B296-FBEA
/// @file
/// Values used by the tests of the stored sound records.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "dsp/record_constants.hpp"

namespace record_test {

/// A payload of a few different bytes.
inline constexpr std::array<std::uint8_t, 4> kPayload{9, 8, 7, 6};

/// A byte that is the kind of no record.
inline constexpr std::uint8_t kUnknownKind = 'Z';

/// The version after the one written now.
inline constexpr std::uint8_t kNewerVersion = dsp::kRecordVersion + 1;

/// A version nothing ever wrote.
inline constexpr std::uint8_t kVersionZero = 0;

/// Bits flipped to damage a byte.
inline constexpr std::uint8_t kFlipMask = 0x5A;

}  // namespace record_test
