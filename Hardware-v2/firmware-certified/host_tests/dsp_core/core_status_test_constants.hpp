// uses-cert: stamp-file GOLD 5818-4117-ED58-F2C9
/// @file
/// CORE_STATUS words of the host tests. This file holds values only.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "dsp_test_constants.hpp"

namespace dsp::test {

/// The two bytes of a write to a 16-bit register.
constexpr auto kRegisterWord = std::to_array<std::uint8_t>({0x00, 0x01});

/// A core sleeping between two samples.
constexpr std::uint16_t kSleepingCore = 0x0003;

/// Every kind of word of a running core: running, sleeping, stalled, and
/// running with bits set above the three of the state.
constexpr auto kRunningCoreWords = std::to_array<std::uint16_t>(
    {0x0001, kSleepingCore, 0x0004, 0x0009});

/// Words that are not silent and whose state is not a running one.
constexpr auto kIdleCoreWords =
    std::to_array<std::uint16_t>({kStoppedCore, 0x0005, 0x0008});

/// Wait of the legacy driver after a write to HIBERNATE or START_CORE.
constexpr std::uint32_t kCoreSettleMs = 1;

/// A core seen running at the third read.
constexpr auto kLateCoreWords =
    std::to_array<std::uint16_t>({0x0000, 0x0000, 0x0001});

/// A core that starts 3 ms after the first read.
constexpr auto kCoreThreeMsLate =
    std::to_array<std::uint16_t>({0x0000, 0x0000, 0x0000, 0x0001});

/// Waits of a core seen running at the third read.
constexpr std::size_t kLateCoreWaits = 2;

/// Status reads of a whole poll window: 100 ms, one read each 1 ms.
constexpr std::size_t kCoreWindowReads = 100;

/// Wait between two reads of the poll.
constexpr std::uint32_t kCorePollMs = 1;

}  // namespace dsp::test
