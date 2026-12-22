// uses-cert: stamp-file GOLD F6D7-2713-CAE5-C9C4
/// @file
/// Values that the tests of the radio transport use. Expected values come
/// from the datasheet and the task, not from the code under test.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/pin_level.hpp"

namespace radio_test {

/// Bytes of one CTS poll: the lead-in and STATUS0 to STATUS3.
constexpr std::size_t kPollLength = 5;

/// What a CTS poll clocks out: only zeros.
constexpr std::array<std::uint8_t, kPollLength> kPollBytes = {};

/// Busy reads before the chip turns ready.
constexpr std::size_t kBusyPolls = 3;

/// A limit that is not a multiple of the 2 ms poll period.
constexpr std::uint64_t kOddTimeoutMs = 5;

/// Polls within kOddTimeoutMs: at 0, 2, 4 and 5 ms.
constexpr std::size_t kOddTimeoutPolls = 4;

/// CTS timeout and boot limit that the task sets.
constexpr std::uint64_t kExpectedCtsTimeoutMs = 500;
constexpr std::uint64_t kExpectedBootTimeoutMs = 3000;

/// Mute reads that the task accepts before giving up.
constexpr std::size_t kExpectedMuteReads = 3;

/// Levels of the INTB line: the chip pulls it low.
constexpr core::PinLevel kIntbLow = core::PinLevel::Low;
constexpr core::PinLevel kIntbHigh = core::PinLevel::High;

/// Transfers of a send to a chip busy once: the write and two polls.
constexpr std::size_t kSendTransfers = 3;

/// Host load of the two bytes AA BB: opcode 0x04, three zeros, payload.
constexpr std::array<std::uint8_t, 6> kHostLoadTransfer = {
    0x04, 0x00, 0x00, 0x00, 0xAA, 0xBB};

/// One byte more than the largest transfer: header 4 and payload 2044.
constexpr std::size_t kTooBigReply = 2049;

}  // namespace radio_test
