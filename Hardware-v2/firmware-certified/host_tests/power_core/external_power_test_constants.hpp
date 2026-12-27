// uses-cert: stamp-file GOLD 93E2-9484-CA34-81AE
/// @file
/// Instants of the tests of the external power query.
#pragma once

#include "core/point.hpp"

namespace power_test {

/// When the reading of these tests was taken.
inline constexpr core::Instant<core::ms> kReadingTaken{
    core::Delay<core::ms>{10000}};

/// An instant past the 49 days where 32-bit milliseconds wrap.
inline constexpr core::Instant<core::ms> kPastTheWrap{
    core::Delay<core::ms>{4294972296}};

/// A millisecond, the step past the limit of a fresh reading.
inline constexpr core::Delay<core::ms> kOneMs{1};

}  // namespace power_test
