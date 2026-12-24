// uses-cert: stamp-file GOLD 259A-44C6-91E5-122C
/// @file
/// Samples and instants written by the tests of the clock.
#pragma once

#include <cstdint>

#include "clock_test_constants.hpp"
#include "core/point.hpp"
#include "svc/time_sample.hpp"

namespace svc_test {

/// The instant that many milliseconds after the boot.
// uses-cert: stamp GOLD 2194-849A-D685-E779
inline core::Instant<core::ms> atMs(std::int64_t milliseconds)
{
    return core::Instant<core::ms>{core::Delay<core::ms>{milliseconds}};
}

/// The UTC time that many seconds after the epoch.
// uses-cert: stamp GOLD 6482-63CA-61F3-0B19
inline svc::UtcTime utcOf(std::int64_t seconds)
{
    return svc::UtcTime{core::Delay<core::s>{seconds}};
}

/// A sample of the source taken at that instant.
// uses-cert: stamp GOLD 28EA-0B58-E0EC-3201
inline svc::TimeSample sampleOf(svc::TimeSource source,
                                std::int64_t takenAtMs)
{
    return {utcOf(kWednesdayNoonUtc), atMs(takenAtMs), source};
}

}  // namespace svc_test
