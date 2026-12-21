// uses-cert: stamp-file GOLD D234-90A5-7860-4306
/// @file
/// Times of the Si4684 transport. Nothing else in the transport holds a
/// number.
#pragma once

#include <cstddef>
#include <cstdint>

#include "radio/radio_constants.hpp"

namespace radio {

/// Longest wait for CTS after an ordinary command.
constexpr std::uint64_t kCtsTimeoutMs = 500;

/// Longest time the whole boot of the chip may take.
constexpr std::uint64_t kBootTimeoutMs = 3000;

/// Pause between two CTS polls.
constexpr std::uint32_t kCtsPollPeriodMs = 2;

/// Level of the INTB line when the chip asks for attention.
constexpr std::uint8_t kIntbActiveLevel = 0;

/// Reads of all ones in a row after which the chip counts as mute.
constexpr std::size_t kMuteReadsLimit = 3;

/// Bytes read to see the status: the lead-in and STATUS0 to STATUS3.
constexpr std::size_t kCtsReplyBytes = kReplyLeadInBytes + kStatusBytes;

}  // namespace radio
