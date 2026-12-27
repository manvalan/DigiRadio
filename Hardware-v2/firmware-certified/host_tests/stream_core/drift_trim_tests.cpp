// uses-cert: stamp-file GOLD F0E6-FEF2-947C-7F7F
/// @file
/// The trim goes the right way, slowly, and never beyond its limit.

#include <gtest/gtest.h>

#include "stream/drift_trim.hpp"
#include "stream_test_constants.hpp"

namespace {

using stream::DriftTrim;
using stream::RingBytes;
using namespace stream_test;

// uses-cert: stamp GOLD 72BD-E1B6-91B0-001C
RingBytes ringAt(core::Size<core::bytes> level)
{
    return RingBytes::make(level, kFullRing).value();
}

/// The trim after so many periods with the ring at this level.
// uses-cert: stamp GOLD 5262-D775-1CD1-BAAC
core::Deviation<core::ppm> trimAfter(core::Size<core::bytes> level,
                                     int periods)
{
    DriftTrim drift;
    core::Instant<core::ms> now = kOpened;
    for (int period = 0; period < periods; ++period) {
        drift.observe(ringAt(level), now);
        now = now + kAtDriftPeriod;
    }
    return drift.trim().value();
}

// uses-cert: stamp GOLD 5B03-9543-1B5D-05A3
TEST(DriftTrim, IsZeroBeforeTheFirstLook)
{
    EXPECT_EQ(DriftTrim().trim().value(), kNoDrift);
}

// uses-cert: stamp GOLD 229C-7F0E-0C8B-CA27
TEST(DriftTrim, StaysAtZeroOnTarget)
{
    EXPECT_EQ(trimAfter(kTargetLevel, kManyPeriods), kNoDrift);
}

// uses-cert: stamp GOLD C235-564F-E342-0822
TEST(DriftTrim, EatsALowRingSlowerAndAHighOneFaster)
{
    EXPECT_EQ(trimAfter(kLowLevel, 1), kOneStep);
    EXPECT_EQ(trimAfter(kHighLevel, 1), kOneStepBack);
}

// uses-cert: stamp GOLD 61C9-4775-99E2-90B7
TEST(DriftTrim, IsProportionalToTheDistanceFromTheTarget)
{
    EXPECT_EQ(trimAfter(kLowLevel, kManyPeriods), kHalfLimit);
}

// uses-cert: stamp GOLD 61C3-5A18-E93F-37DB
TEST(DriftTrim, NeverGoesBeyondTheLimit)
{
    EXPECT_EQ(trimAfter(kEmptyRing, kManyPeriods), kDriftLimit);
    EXPECT_EQ(trimAfter(kFullRing, kManyPeriods), kDriftFloor);
}

// uses-cert: stamp GOLD 54AF-619B-5328-D2C1
core::Deviation<core::ppm> secondLook(core::Delay<core::ms> later)
{
    DriftTrim drift;
    drift.observe(ringAt(kEmptyRing), kOpened);
    drift.observe(ringAt(kEmptyRing), kOpened + later);
    return drift.trim().value();
}

// uses-cert: stamp GOLD 38FF-5585-D7F0-03B3
TEST(DriftTrim, MovesAtMostOncePerPeriod)
{
    EXPECT_EQ(secondLook(kBeforeDriftPeriod), kOneStep);
    EXPECT_EQ(secondLook(kAtDriftPeriod), kOneStep + kOneStep);
    EXPECT_EQ(secondLook(kAfterDriftPeriod), kOneStep + kOneStep);
}

// uses-cert: stamp GOLD 1492-5FD0-35D3-4DE1
TEST(DriftTrim, ARingWithoutMemoryAsksForNothing)
{
    DriftTrim drift;
    drift.observe(RingBytes::make(kEmptyRing, kEmptyRing).value(), kOpened);
    EXPECT_EQ(drift.trim().value(), kNoDrift);
}

}  // namespace
