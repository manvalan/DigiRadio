// uses-cert: stamp-file GOLD 0B81-36FB-9B10-6516
/// @file
/// Values that the tuner host tests use, from AN649 and the legacy driver.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio_test {

/// Reply of five bytes: CTS, STC not reached yet.
constexpr std::array<std::uint8_t, 5> kStcPending = {0, 0x80, 0, 0, 0};

/// CTS and STCINT.
constexpr std::array<std::uint8_t, 5> kStcDone = {0, 0x81, 0, 0, 0};

/// CTS and ERR_CMD.
constexpr std::array<std::uint8_t, 5> kRefused = {0, 0xC0, 0, 0, 0};

/// A chip that does not drive the bus.
constexpr std::array<std::uint8_t, 5> kSilent = {0xFF, 0xFF, 0xFF, 0xFF,
                                                 0xFF};

/// Pending polls before the STC in the tests.
constexpr std::size_t kPendingPolls = 3;

/// A wait for the STC and the polls it makes: at 0, 20 and 30 ms.
constexpr std::uint64_t kShortStcMs = 30;
constexpr std::size_t kShortStcPolls = 3;

/// STC limits: 150 ms of the card plus margin; the legacy 250 polls of
/// 20 ms for DAB.
constexpr std::uint64_t kExpectedFmStcMs = 500;
constexpr std::uint64_t kExpectedDabStcMs = 5000;

/// Pending replies enough to pass any STC limit.
constexpr std::size_t kMoreThanOneTimeout = 1000;

/// Lead-in and STATUS0 to STATUS3 of a ready chip, before a payload.
constexpr std::array<std::uint8_t, 5> kReplyHead = {0, 0x80, 0, 0, 0};

/// Bytes asked for to see SIZE: the head and two bytes.
constexpr std::size_t kSizeReadBytes = 7;

/// SIZE 2042 (with its own two bytes, one more than a 2048-byte read can
/// carry) and SIZE 5 (with its own two, less than the list header).
constexpr std::array<std::uint8_t, 7> kHugeListHead = {
    0, 0x80, 0, 0, 0, 0xFA, 0x07};
constexpr std::array<std::uint8_t, 7> kTinyListHead = {
    0, 0x80, 0, 0, 0, 0x05, 0x00};

}  // namespace radio_test
