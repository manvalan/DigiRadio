// uses-cert: stamp-file GOLD 4F7A-BE24-A17A-D482
/// @file
/// Host tests of the source selector leaving the standby: a refused or
/// failed reopening keeps its cause and is still owed.
#include <gtest/gtest.h>

#include <expected>

#include "source_selector_fixture.hpp"
#include "svc/source_selector.hpp"

namespace {

using svc::AudioSource;
using svc::SourceError;
using svc_test::Answer;
using svc_test::Call;
using svc_test::CallLog;
using svc_test::SourceSelectorFixture;

/// An unmute the chip refuses because the sound is held keeps its cause:
/// whoever left the standby learns that the sound is held, not that the
/// driver failed.
// uses-cert: stamp GOLD 0CCB-F3B4-6E16-D503
TEST_F(SourceSelectorFixture, AHeldUnmuteOnLeaveKeepsItsCause)
{
    routeInitialSource();
    ASSERT_TRUE(selector_.enter().has_value());
    mute_.unmuteAnswer = std::unexpected(SourceError::HeldStandby);

    const auto left = selector_.leave();

    ASSERT_FALSE(left.has_value());
    EXPECT_TRUE(svc::isHeld(left.error()));
}

/// A leave whose unmute failed is still owed: the next leave sends the
/// unmute again instead of saying the standby is over with the output shut.
// uses-cert: stamp GOLD 41ED-ABAC-652B-4B73
TEST_F(SourceSelectorFixture, ALeaveAfterAFailedUnmuteUnmutesAgain)
{
    routeInitialSource();
    ASSERT_TRUE(selector_.enter().has_value());
    mute_.unmuteAnswer = std::unexpected(SourceError::HeldStandby);
    static_cast<void>(selector_.leave());
    mute_.unmuteAnswer = Answer{};
    log_.clear();

    EXPECT_TRUE(selector_.leave().has_value());

    EXPECT_EQ(log_, CallLog{Call::Unmute});
}

/// Out of a standby, a leave does not unmute a DSP that still waits for its
/// start-up volume: it goes through the whole switch, as the sync does.
// uses-cert: stamp GOLD C44B-40E4-400E-A031
TEST_F(SourceSelectorFixture, ALeaveWithTheVolumeStillDueDoesNotUnmute)
{
    routeInitialSource();
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);
    static_cast<void>(selector_.select(AudioSource::Bluetooth));
    mute_.unmuteAnswer = Answer{};
    analog_.epoch = analog_.epoch.next();
    volume_.answer = std::unexpected(svc::VolumeError::NotReady);
    log_.clear();

    EXPECT_EQ(selector_.leave(), std::unexpected(SourceError::VolumeFailed));

    EXPECT_EQ(log_, (CallLog{Call::Mute, Call::Wait, Call::Volume}));
}

/// After a refused leave nothing opens the output behind the standby: the
/// same source asked again sends no unmute.
// uses-cert: stamp GOLD 2C78-E656-C86A-FE38
TEST_F(SourceSelectorFixture, ARefusedLeaveLeavesTheOutputShut)
{
    routeInitialSource();
    ASSERT_TRUE(selector_.enter().has_value());
    mute_.unmuteAnswer = std::unexpected(SourceError::HeldStopping);
    ASSERT_FALSE(selector_.leave().has_value());
    mute_.unmuteAnswer = Answer{};
    log_.clear();

    EXPECT_TRUE(selector_.select(AudioSource::Fm).has_value());

    EXPECT_EQ(log_, CallLog{});
}

/// An unmute that failed for the bus is told as a failed unmute, and the
/// next leave asks it again.
// uses-cert: stamp GOLD 1D8A-2C49-EA1E-7363
TEST_F(SourceSelectorFixture, ABrokenUnmuteOnLeaveIsAFailedUnmuteStillOwed)
{
    routeInitialSource();
    ASSERT_TRUE(selector_.enter().has_value());
    mute_.unmuteAnswer = std::unexpected(SourceError::MuteFailed);
    EXPECT_EQ(selector_.leave(),
              std::unexpected(SourceError::UnmuteFailed));
    mute_.unmuteAnswer = Answer{};
    log_.clear();

    EXPECT_TRUE(selector_.leave().has_value());

    EXPECT_EQ(log_, CallLog{Call::Unmute});
}

/// With the supply off a leave asks nothing, also while the route is still
/// owed: the standby is forgotten before the route is looked at.
// uses-cert: stamp GOLD 8FF7-A168-0AC7-98EB
TEST_F(SourceSelectorFixture, ALeaveWithTheSupplyOffAsksNoOwedRoute)
{
    ASSERT_TRUE(selector_.enter().has_value());
    analog_.on = false;
    log_.clear();

    EXPECT_TRUE(selector_.leave().has_value());

    EXPECT_TRUE(log_.empty());
}

/// An unmute refused because the supply is off keeps that cause, and is
/// still owed: the next leave asks it again.
// uses-cert: stamp GOLD 7F4B-F8D2-9C8C-8232
TEST_F(SourceSelectorFixture, AnUnpoweredUnmuteOnLeaveKeepsItsCause)
{
    routeInitialSource();
    ASSERT_TRUE(selector_.enter().has_value());
    mute_.unmuteAnswer = std::unexpected(SourceError::AnalogOff);
    EXPECT_EQ(selector_.leave(), std::unexpected(SourceError::AnalogOff));
    mute_.unmuteAnswer = Answer{};
    log_.clear();

    EXPECT_TRUE(selector_.leave().has_value());

    EXPECT_EQ(log_, CallLog{Call::Unmute});
}

}  // namespace
