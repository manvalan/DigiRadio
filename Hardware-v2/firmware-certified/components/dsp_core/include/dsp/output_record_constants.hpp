// uses-cert: stamp-file GOLD D394-FDAA-237C-DF90
/// @file
/// Layout of the record of an output. Values only: no function lives here.
#pragma once

#include <cstddef>
#include <cstdint>

#include "dsp/correction_constants.hpp"

namespace dsp {

/// Numbers of one stage: b0, b1, b2, a1, a2.
constexpr std::size_t kImportedNumbers = 5;

/// Bytes of one number: the bits of a double, low half first.
constexpr std::size_t kRecordNumberBytes = 8;

/// Bits of each half of a number.
constexpr std::uint32_t kRecordHalfBits = 32;

/// Bytes of the delay, in milliseconds.
constexpr std::size_t kOutputDelayBytes = 4;

/// Delay, then every stage.
constexpr std::size_t kOutputPayloadBytes =
    kOutputDelayBytes
    + kMaxCorrectionStages * kImportedNumbers * kRecordNumberBytes;

}  // namespace dsp
