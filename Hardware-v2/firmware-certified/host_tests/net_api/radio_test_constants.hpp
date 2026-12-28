// uses-cert: stamp-file GOLD 5AE8-30D3-0594-DFB3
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

/// Counters of the following.
constexpr std::uint32_t kHunts = 9;
constexpr std::uint32_t kSwitches = 4;
constexpr std::uint32_t kDabHunts = 3;
constexpr std::uint32_t kReturns = 5;

/// Interval of the return to DAB, in minutes, and one past the longest.
constexpr std::int64_t kReturnMinutes = 15;
constexpr std::int64_t kLongestReturn = 120;

/// Alternate frequency taken, in kHz.
constexpr std::int32_t kAlternateKhz = 101500;

/// Score of a signal and blocks with a wrong check.
constexpr std::int32_t kScore = 80;
constexpr std::uint32_t kFibErrors = 6;

/// Milliseconds since the last tune.
constexpr std::int64_t kTuneAgeMs = 4500;

/// Part of a sweep done and a carrier to noise ratio.
constexpr std::int32_t kProgress = 40;
constexpr std::int32_t kCnr = 12;

/// An antenna setting and the largest one.
constexpr std::uint8_t kCap = 37;
constexpr std::uint8_t kLargestCap = 128;

/// A crystal calibration and a measured offset.
constexpr std::int32_t kCrystalHz = 19199750;
constexpr std::uint8_t kBias = 72;
constexpr std::uint8_t kTrim = 5;
constexpr std::int32_t kOffsetPpm = -13;

}  // namespace api_test
