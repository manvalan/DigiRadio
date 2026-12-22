// uses-cert: stamp-file GOLD 7CEE-ABCA-1672-EC3B
/// @file
/// Sample values of the radio adapter tests. Every value is synthetic.
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio_api_test {

/// An FM channel of the band, and a frequency outside it.
constexpr std::uint32_t kFmKhz = 104500;
constexpr std::uint32_t kBadFmKhz = 200000;

/// Index of a channel of the plan, and one past the plan.
constexpr std::uint8_t kDabIndex = 30;
constexpr std::uint8_t kBadDabIndex = 200;

/// A service with two components, and one without any.
constexpr std::uint32_t kServiceId = 4660;
constexpr std::uint32_t kEmptyServiceId = 4661;
constexpr std::uint16_t kComponentId = 77;
constexpr std::uint16_t kSecondComponentId = 78;

/// Label of the sample service.
constexpr char kLabel[] = "Uno";

/// FM measure.
constexpr std::int8_t kRssi = -3;
constexpr std::int8_t kSnr = -12;
constexpr std::int16_t kFreqOffPpm = -4;

/// DAB measure.
constexpr std::uint8_t kCnr = 14;
constexpr std::uint8_t kFicQuality = 98;

/// Requests of a list that had to be loaded first, and of a play after it.
constexpr std::size_t kLoadedListRequests = 3;
constexpr std::size_t kPlayAfterLoadRequests = 4;

}  // namespace radio_api_test
