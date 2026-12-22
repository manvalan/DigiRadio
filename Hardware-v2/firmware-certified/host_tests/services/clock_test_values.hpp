// uses-cert: stamp-file GOLD 67ED-E12A-6743-1ABA
/// @file
/// Samples and instants written by the tests of the clock.
#pragma once

#include <cstdint>

#include "clock_test_constants.hpp"
#include "core/point.hpp"
#include "svc/time_sample.hpp"

namespace svc_test {

/// The instant that many milliseconds after the boot.
// uses-cert: stamp GOLD 060B-93CA-B009-5682
inline core::Instant<core::ms> atMs(std::int64_t milliseconds)
{
    return core::Instant<core::ms>{core::Delay<core::ms>{milliseconds}};
}

/// The UTC time that many seconds after the epoch.
// uses-cert: stamp GOLD 9844-CE63-0EB0-9D7B
inline svc::UtcTime utcOf(std::int64_t seconds)
{
    return svc::UtcTime{core::Delay<core::s>{seconds}};
}

/// A sample of the source taken at that instant.
// uses-cert: stamp GOLD F8C2-58EB-F6AC-B9D8
inline svc::TimeSample sampleOf(svc::TimeSource source,
                                std::int64_t takenAtMs)
{
    return {utcOf(kWednesdayNoonUtc), atMs(takenAtMs), source};
}

}  // namespace svc_test
