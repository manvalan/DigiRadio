// uses-cert: stamp-file GOLD C055-3932-2EAF-6334
/// @file
/// One reading of the UTC time, with where and when it was taken.
#pragma once

#include <cstdint>

#include "core/point.hpp"
#include "svc/utc_time.hpp"

namespace svc {

/// Where a time comes from, best first: the order is the rank.
enum class TimeSource : std::uint8_t { Network, Dab, App, Retained };

/// Why a sample was not taken.
enum class SyncRefusal : std::uint8_t {
    Implausible,
    BetterSourceActive,
    Outdated
};

/// The UTC time, the instant of the monotonic clock at which it was true,
/// and its source.
// uses-cert: stamp GOLD 4C96-54DF-920C-F692
struct TimeSample {
    UtcTime utc;
    core::Instant<core::ms> takenAt;
    TimeSource source;

    /// Equal when all three are equal.
    [[nodiscard]] bool operator==(const TimeSample&) const = default;
};

}  // namespace svc
