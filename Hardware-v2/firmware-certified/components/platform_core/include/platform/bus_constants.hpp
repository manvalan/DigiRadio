// uses-cert: stamp-file GOLD FFBC-F682-AEF4-FCAD
/// @file
/// Timing values of the board buses. This file holds values only, so that
/// every number has one name.
#pragma once

#include <cstdint>
#include <limits>

#include "core/bounded.hpp"
#include "core/quantity.hpp"

namespace platform {

/// Waits an I2C transfer may be given.
// uses-cert: stamp GOLD 9A3F-1D76-67C8-DAE5
struct I2cTimeoutRange {
    /// No wait at all.
    static constexpr core::Delay<core::ms> kMin{0};
    /// The longest wait the bus has ever accepted.
    static constexpr core::Delay<core::ms> kMax{
        std::numeric_limits<std::uint32_t>::max()};
};

/// Time an I2C transfer may wait, always inside I2cTimeoutRange.
using I2cTimeout = core::Bounded<core::Delay<core::ms>, I2cTimeoutRange>;

/// Time an I2C transfer may wait for the device before it fails with
/// Timeout, when the caller gives no other limit.
constexpr I2cTimeout kI2cDefaultTimeout =
    I2cTimeout::fixed(core::Delay<core::ms>{50});

}  // namespace platform
