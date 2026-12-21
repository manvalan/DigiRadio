// uses-cert: stamp-file GOLD 3611-412B-CD6D-4B6D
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

}  // namespace api_test
