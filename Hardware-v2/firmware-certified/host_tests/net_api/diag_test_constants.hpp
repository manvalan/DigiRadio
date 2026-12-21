// uses-cert: stamp-file GOLD 272D-EB04-88C5-19AE
/// @file
/// Values used only by the diag tests.
#pragma once

#include <cstdint>

#include "boot/app_identity.hpp"

namespace api_test {

/// Figures of a sample run.
constexpr std::int32_t kResetCode = 1;
constexpr std::uint64_t kUptimeSeconds = 120;
constexpr std::uint32_t kHeapFree = 200000;
constexpr std::uint32_t kHeapMin = 150000;
constexpr std::uint32_t kPsramFree = 8000000;
constexpr std::uint32_t kLargestBlock = 90000;
constexpr std::uint32_t kStackFree = 800;
constexpr std::uint32_t kMillivolts = 3900;
constexpr std::uint32_t kPercent = 80;
constexpr std::uint32_t kChargerStatus = 36;
constexpr std::uint32_t kChargerFault = 0;

/// An identifier read from the EEPROM.
constexpr boot::Eui64 kDiagEui{0, 4, 0, 0, 0, 0, 0, 1};

/// What an erased EEPROM reads.
constexpr boot::Eui64 kErasedDiagEui{0xFF, 0xFF, 0xFF, 0xFF,
                                     0xFF, 0xFF, 0xFF, 0xFF};

}  // namespace api_test
