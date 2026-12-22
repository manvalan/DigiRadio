// uses-cert: stamp-file GOLD DFD3-FEB3-74DA-BF79
/// @file
/// Host tests of the clock time of group 4A.

#include <gtest/gtest.h>

#include "radio/ct_tracker.hpp"
#include "rds_frames.hpp"

namespace {

/// A 4A group of these words.
// uses-cert: stamp GOLD F9B8-FD01-2539-9BEE
radio::RdsGroup clockGroup(const radio_test::ClockWords& words,
                           std::uint8_t errors = 0)
{
    return radio_test::groupOf(
        {{radio_test::kPi, words[0], words[1], words[2]}, errors});
}

/// A read instant.
// uses-cert: stamp GOLD 41D1-DE9D-839E-4A1D
core::Instant<core::ms> at(std::int64_t ms)
{
    return core::Instant<core::ms>{core::Delay<core::ms>{ms}};
}

/// Seconds of the trusted reading, or -1.
// uses-cert: stamp GOLD 34DA-2DB4-0203-6FE4
std::int64_t trustedSeconds(const radio::CtTracker& ct)
{
    const auto reading = ct.trusted();
    return reading ? reading->utc.fromOrigin().value() : std::int64_t{-1};
}

/// The seconds a group decodes to, or -1.
// uses-cert: stamp GOLD 5D3F-7F91-9795-25E9
std::int64_t decoded(const radio_test::ClockWords& words,
                     std::uint8_t errors = 0)
{
    const auto utc = radio::decodeClockTime(clockGroup(words, errors));
    return utc ? utc->fromOrigin().value() : std::int64_t{-1};
}

}  // namespace

/// UTC from MJD, hour and minute; the local offset is not applied.
// uses-cert: stamp GOLD 8C51-6C5D-9E95-2B87
TEST(ClockTime, DecodesUtc)
{
    EXPECT_EQ(decoded(radio_test::kAt0530), radio_test::kUnixAt0530);
    EXPECT_EQ(decoded(radio_test::kLastMinute), radio_test::kUnixLastMinute);
}

/// Unset or impossible values are no time.
// uses-cert: stamp GOLD 4933-372E-6ED5-3CE6
TEST(ClockTime, RefusesImplausible)
{
    EXPECT_EQ(decoded(radio_test::kNotSet), -1);
    EXPECT_EQ(decoded(radio_test::kHour24), -1);
    EXPECT_EQ(decoded(radio_test::kMinute60), -1);
    EXPECT_EQ(decoded(radio_test::kBefore1970), -1);
    EXPECT_EQ(decoded(radio_test::kAfter2099), -1);
}

/// Rejected blocks and other groups are no time.
// uses-cert: stamp GOLD 0B1F-D202-A56A-5C13
TEST(ClockTime, RefusesBadBlocks)
{
    EXPECT_EQ(decoded(radio_test::kAt0530, radio_test::kBleDLost), -1);
    EXPECT_EQ(decoded(radio_test::kAt0530, radio_test::kBleBLost), -1);
    const auto other = radio_test::groupOf({radio_test::kWords, 0});
    EXPECT_FALSE(radio::decodeClockTime(other).has_value());
}

/// The first time is offered to views, not to the clock.
// uses-cert: stamp GOLD E416-708B-0D46-89F5
TEST(CtTracker, FirstReadingIsNotTrusted)
{
    radio::CtTracker ct;
    ct.apply(clockGroup(radio_test::kAt0530), at(radio_test::kReadMs));
    ASSERT_TRUE(ct.latest().has_value());
    EXPECT_EQ(ct.latest()->readAt, at(radio_test::kReadMs));
    EXPECT_EQ(trustedSeconds(ct), -1);
}

/// A second time that moved like the board clock makes it trusted.
// uses-cert: stamp GOLD 0301-AA6A-D0AC-1D53
TEST(CtTracker, CoherentSecondReadingIsTrusted)
{
    radio::CtTracker ct;
    ct.apply(clockGroup(radio_test::kAt0530), at(radio_test::kReadMs));
    ct.apply(clockGroup(radio_test::kAt0531), at(radio_test::kWithinMs));
    ASSERT_TRUE(ct.trusted().has_value());
    EXPECT_EQ(ct.trusted(), ct.latest());
}

/// A jump, a slow read or the same group twice is not coherent.
// uses-cert: stamp GOLD 0AF8-621E-A028-374D
TEST(CtTracker, IncoherentReadingsAreNotTrusted)
{
    radio::CtTracker ct;
    ct.apply(clockGroup(radio_test::kAt0530), at(radio_test::kReadMs));
    ct.apply(clockGroup(radio_test::kAt0530), at(radio_test::kReadMs));
    ct.apply(clockGroup(radio_test::kAt0545), at(radio_test::kMinuteLaterMs));
    EXPECT_EQ(trustedSeconds(ct), -1);
    ct.reset();
    ct.apply(clockGroup(radio_test::kAt0530), at(radio_test::kReadMs));
    ct.apply(clockGroup(radio_test::kAt0531), at(radio_test::kBeyondMs));
    EXPECT_EQ(trustedSeconds(ct), -1);
}

/// reset() forgets both.
// uses-cert: stamp GOLD 636D-F2C7-E8E0-DF32
TEST(CtTracker, ResetForgets)
{
    radio::CtTracker ct;
    ct.apply(clockGroup(radio_test::kAt0530), at(radio_test::kReadMs));
    ct.apply(clockGroup(radio_test::kAt0531), at(radio_test::kWithinMs));
    ct.reset();
    EXPECT_FALSE(ct.latest().has_value());
    EXPECT_FALSE(ct.trusted().has_value());
}
