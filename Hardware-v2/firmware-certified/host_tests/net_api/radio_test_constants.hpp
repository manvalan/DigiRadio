// uses-cert: stamp-file GOLD EC5F-5C67-B966-4D29
/// @file
/// Numbers of the tests of the radio routes.
#pragma once

#include <cstddef>
#include <cstdint>

namespace api_test {

/// A frequency of the FM band, in kHz.
constexpr std::int32_t kStationKhz = 98400;

/// The centre of the DAB channel 12A, in kHz.
constexpr std::int32_t kEnsembleKhz = 223936;

/// Signal strength of a station, in dBuV.
constexpr std::int32_t kStationRssi = 34;

/// Signal to noise ratio of a station, in dB.
constexpr std::int32_t kStationSnr = 21;

/// Steps a search took.
constexpr std::uint32_t kStepsTaken = 7;

/// Identifiers of a DAB service.
constexpr std::uint8_t kEnsembleIndex = 25;
constexpr std::uint32_t kServiceNumber = 1234;
constexpr std::uint32_t kComponentNumber = 5;

/// A step limit of a request, and the largest one.
constexpr std::uint8_t kAskedSteps = 12;
constexpr std::uint8_t kLargestSteps = 255;

/// Step limits of the two bands when none is asked.
constexpr std::uint8_t kFmSteps = 45;
constexpr std::uint8_t kDabSteps = 38;

/// Longest name a search takes, in bytes.
constexpr std::size_t kLongestName = 48;

}  // namespace api_test
