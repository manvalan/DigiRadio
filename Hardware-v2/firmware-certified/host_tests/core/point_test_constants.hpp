// uses-cert: stamp-file GOLD 3FAC-7747-18F1-5E3A
/// @file
/// Values used only by the tests of the positions.
#pragma once

#include <cstdint>

namespace core_test {

/// An early reading of the clock, in milliseconds.
constexpr std::int64_t kEarlyMs = 1000;

/// A later reading of the clock, in milliseconds.
constexpr std::int64_t kLateMs = 4000;

/// Time from the early to the late reading.
constexpr std::int64_t kElapsedMs = 3000;

/// A reading after the 32 bit millisecond counter would have wrapped.
constexpr std::int64_t kPastWrapMs = 5000000000;

/// An address in flash.
constexpr std::int64_t kImageAddress = 65536;

/// Length of a block of flash.
constexpr std::int64_t kBlockBytes = 4096;

/// The address one block ahead.
constexpr std::int64_t kNextAddress = 69632;

}  // namespace core_test
