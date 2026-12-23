// uses-cert: stamp-file GOLD C09E-2A6B-55DE-4C33
/// @file
/// CORE_STATUS words of the host tests. This file holds values only.
#pragma once

#include <array>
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

}  // namespace dsp::test
