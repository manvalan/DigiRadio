// uses-cert: stamp-file GOLD 936A-4A85-051D-6770
/// @file
/// Values used only by the net_api host tests.
#pragma once

#include <cstddef>
#include <cstdint>

namespace api_test {

/// Levels of nesting that are still accepted, the outer object included.
constexpr std::size_t kDeepestAccepted = 4;

/// Members of one object that are still accepted.
constexpr std::size_t kMostMembers = 32;

/// Bytes of the largest body that is still accepted.
constexpr std::size_t kLargestBody = 2048;

/// A whole negative number.
constexpr std::int64_t kNegativeWhole = -42;

/// A decimal number of the contract, such as a level in dB.
constexpr double kNegativeDecimal = -20.5;

/// A whole number that does not fit 32 bits.
constexpr std::int64_t kBeyondInt32 = 5000000000;

/// The largest number that fits 64 bits.
constexpr std::int64_t kLargestWhole = 9223372036854775807;

/// A number written with an exponent.
constexpr double kExponentValue = 1500;

/// Elements of the list of the array tests.
constexpr std::size_t kListSize = 3;

/// Last element of that list.
constexpr std::int64_t kLastElement = 9;

/// Numbers written by the builder tests.
constexpr double kWholeLevel = -20;
constexpr double kQuarter = 0.25;
constexpr double kHundred = 100;
constexpr double kNegativeZero = -0.0;
constexpr double kTinyNegative = -0.001;
constexpr double kThreeDecimals = 1.239;
constexpr double kHugeWhole = 1e21;

/// Largest unsigned number of 64 bits.
constexpr std::uint64_t kLargestUnsigned = 18446744073709551615U;

/// Smallest signed number of 64 bits.
constexpr std::int64_t kSmallestWhole = -9223372036854775807 - 1;

/// Values of the tuner contract tests, as in the legacy tests.
constexpr std::uint32_t kFmKhz = 101500;
constexpr std::int32_t kRssi = -20;
constexpr std::int32_t kSnr = 25;
constexpr std::int32_t kFreqOff = -4;
constexpr std::uint8_t kVolume = 40;
constexpr std::uint16_t kProgramId = 21;
constexpr std::uint8_t kDabIndex = 12;
constexpr std::uint8_t kFicQuality = 90;
constexpr std::uint32_t kServiceId = 42;
constexpr std::uint32_t kComponentId = 7;
constexpr std::uint32_t kSlideId = 3;

/// Identifiers of the service of the legacy list test.
constexpr std::uint32_t kListedService = 1;
constexpr std::uint32_t kListedComponent = 2;

/// Ends of the tune ranges and an antenna capacitor value.
constexpr std::uint32_t kLowestFmKhz = 64000;
constexpr std::uint32_t kHighestFmKhz = 108000;
constexpr std::uint8_t kHighestDabIndex = 37;
constexpr std::uint8_t kHighestAntcap = 128;
constexpr std::uint32_t kLargestId = 4294967295U;

/// Q of the first band of the factory profile.
constexpr double kFineQ = 1.414;

/// Clock reading at which a power command arrives.
constexpr std::uint32_t kCommandAtMs = 12345;

}  // namespace api_test
