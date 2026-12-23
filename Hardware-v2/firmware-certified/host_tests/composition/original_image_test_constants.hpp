// uses-cert: stamp-file GOLD E3DB-AE3A-0739-5476
/// @file
/// Values of the tests of the original image.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace composition_test {

/// Instant of the first turn of the periodic work.
inline constexpr core::Delay<core::ms> kBootDelay{5000};

/// The expected wait between two reads.
inline constexpr core::Delay<core::ms> kExpectedRetryWait{10000};

/// Less than the wait.
inline constexpr core::Delay<core::ms> kShortOfWait{9999};

/// Reads of one boot, the first and the retries.
inline constexpr int kExpectedAttempts = 3;

/// Runs of the job that the concurrent reader overlaps.
inline constexpr int kOverlappingReads = 1000;

/// First byte of the digest of slot 0; each slot has its own.
inline constexpr std::uint8_t kDigestSeed = 0xA0;

}  // namespace composition_test
