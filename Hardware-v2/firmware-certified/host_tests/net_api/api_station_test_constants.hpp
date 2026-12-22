// uses-cert: stamp-file GOLD FB50-A50F-AF2A-666B
/// @file
/// Numbers of the station tests of net_api.
#pragma once

#include <cstdint>

namespace api_test {

/// Station of the legacy round-trip test.
constexpr std::uint32_t kJazzKhz = 101500;
constexpr int kJazzSlot = 3;

/// DAB station of the legacy parse test.
constexpr std::uint8_t kBbcIndex = 12;
constexpr std::uint32_t kBbcService = 42;
constexpr std::uint32_t kBbcComponent = 1;

/// The six values of the FM limits of the stations API, in kHz: the range is
/// 87.5 to 108 MHz in steps of 50 kHz.
constexpr std::uint32_t kFmAccepted[] = {87500, 100050, 108000};
constexpr std::uint32_t kFmRefused[] = {87450, 108050, 100025};

}  // namespace api_test
