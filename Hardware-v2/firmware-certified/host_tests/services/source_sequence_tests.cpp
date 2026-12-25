// uses-cert: stamp-file GOLD BF4B-D718-6742-EC83
/// @file
/// The exact calls and waits of a change, per source and per failure.
#include <gtest/gtest.h>

#include <expected>
#include <vector>

#include "source_selector_fixture.hpp"
#include "svc/source_constants.hpp"

namespace {

using svc::AudioSource;
using svc::SourceError;
using svc_test::Call;
using svc_test::CallLog;
using svc_test::kPowerUpSwitch;
using svc_test::kWholeSwitch;
using svc_test::SourceSelectorFixture;

using Sources = std::vector<AudioSource>;
using Waits = std::vector<core::Delay<core::ms>>;

/// The wait of one change that goes past the mute.
const Waits kOneSettle{svc::kSourceMuteSettle};

/// The calls after a power-on when the route is refused once.
const CallLog kPowerUpRewrite{Call::Mute,  Call::Wait,    Call::Volume,
                              Call::Route, Call::Route,   Call::Profile,
                              Call::Unmute};

/// The calls after a power-on when no route is taken.
const CallLog kPowerUpNoRoute{Call::Mute,  Call::Wait,  Call::Volume,
                              Call::Route, Call::Route, Call::Unmute};

/// Fixture run once for each source that can be listened to.
// uses-cert: stamp GOLD FFF9-EC27-73F8-27D3
class SourceSequence : public SourceSelectorFixture,
                       public ::testing::WithParamInterface<AudioSource> {
protected:
    /// A source other than the one under test.
    // uses-cert: stamp GOLD E026-13E8-B66D-4589
    AudioSource other() const
    {
        return GetParam() == AudioSource::Fm ? AudioSource::Esp32
                                             : AudioSource::Fm;
    }
};

// uses-cert: stamp GOLD D5A9-CDEA-1F45-506E
TEST_P(SourceSequence, AChangeMakesTheWholeSequenceWithOneWait)
{
    ASSERT_TRUE(selector_.select(other()).has_value());
    log_.clear();
    route_.routed.clear();
    wait_.waited.clear();
    profile_.applied.clear();

    EXPECT_TRUE(selector_.select(GetParam()).has_value());

    EXPECT_EQ(log_, kWholeSwitch);
    EXPECT_EQ(wait_.waited, kOneSettle);
    EXPECT_EQ(route_.routed, Sources{GetParam()});
    EXPECT_EQ(profile_.applied, Sources{GetParam()});
}

// uses-cert: stamp GOLD A377-4CC7-5839-EF2A
TEST_P(SourceSequence, TheFirstChangeAfterAPowerOnSetsTheVolume)
{
    EXPECT_TRUE(selector_.select(GetParam()).has_value());

    EXPECT_EQ(log_, kPowerUpSwitch);
    EXPECT_EQ(wait_.waited, kOneSettle);
    EXPECT_EQ(route_.routed, Sources{GetParam()});
}

INSTANTIATE_TEST_SUITE_P(Listenable, SourceSequence,
                         ::testing::Values(AudioSource::Fm, AudioSource::Dab,
                                           AudioSource::Esp32,
                                           AudioSource::Beep));

// uses-cert: stamp GOLD 7457-6DAC-7A6D-C6CE
TEST_F(SourceSelectorFixture, AFailedMuteWaitsForNothing)
{
    routeInitialSource();
    mute_.muteAnswer = std::unexpected(SourceError::MuteFailed);

    EXPECT_FALSE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_TRUE(wait_.waited.empty());
    EXPECT_TRUE(route_.routed.empty());
}

// uses-cert: stamp GOLD 7268-B581-1346-B283
TEST_F(SourceSelectorFixture, AFailedVolumeStopsAfterTheWait)
{
    volume_.answer = std::unexpected(svc::VolumeError::NotReady);

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::VolumeFailed));

    EXPECT_EQ(log_, (CallLog{Call::Mute, Call::Wait, Call::Volume}));
    EXPECT_EQ(wait_.waited, kOneSettle);
    EXPECT_EQ(selector_.current(), AudioSource::Fm);
}

// uses-cert: stamp GOLD B765-5243-3B31-2A76
TEST_F(SourceSelectorFixture, ARefusalAfterAPowerOnWritesTheOldSource)
{
    route_.refused = {AudioSource::Dab};

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::RouteFailed));

    EXPECT_EQ(log_, kPowerUpRewrite);
    EXPECT_EQ(wait_.waited, kOneSettle);
}

// uses-cert: stamp GOLD 4959-56F7-B086-D004
TEST_F(SourceSelectorFixture, ReapplyWithNoRouteTakenStillUnmutes)
{
    routeInitialSource();
    route_.refused = {AudioSource::Fm};

    EXPECT_EQ(selector_.reapply(),
              std::unexpected(SourceError::RouteFailed));

    EXPECT_EQ(log_, kPowerUpNoRoute);
    EXPECT_EQ(wait_.waited, kOneSettle);
}

// uses-cert: stamp GOLD 208C-B82C-4E81-B326
TEST_F(SourceSelectorFixture, ARefusedRouteOutranksAFailedUnmute)
{
    routeInitialSource();
    route_.refused = {AudioSource::Dab};
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::RouteFailed));
    EXPECT_EQ(log_, svc_test::kSwitchWithRewrite);
}

// uses-cert: stamp GOLD AE3A-6CBA-8869-6260
TEST_F(SourceSelectorFixture, AFailedUnmuteComesAfterTheWholeSequence)
{
    routeInitialSource();
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::UnmuteFailed));
    EXPECT_EQ(log_, kWholeSwitch);
}

// uses-cert: stamp GOLD DBD5-7948-1ADA-8E29
TEST_F(SourceSelectorFixture, LeaveBeforeAnyRouteMakesTheFirstChange)
{
    ASSERT_TRUE(selector_.enter().has_value());
    EXPECT_EQ(log_, CallLog{Call::Mute});
    EXPECT_TRUE(wait_.waited.empty());
    log_.clear();

    EXPECT_TRUE(selector_.leave().has_value());

    EXPECT_EQ(log_, kPowerUpSwitch);
    EXPECT_EQ(wait_.waited, kOneSettle);
}

// uses-cert: stamp GOLD D9C4-81A8-09AE-0FA5
TEST_F(SourceSelectorFixture, LeaveReportsARefusedRouteAndUnmutes)
{
    routeInitialSource();
    ASSERT_TRUE(selector_.enter().has_value());
    route_.refused = {AudioSource::Fm, AudioSource::Dab};
    ASSERT_FALSE(selector_.select(AudioSource::Dab).has_value());
    log_.clear();

    EXPECT_EQ(selector_.leave(),
              std::unexpected(SourceError::RouteFailed));
    EXPECT_EQ(log_, svc_test::kSwitchWithRewrite);
}

// uses-cert: stamp GOLD 5A92-8376-2F34-B09D
TEST_F(SourceSelectorFixture, StandbyStaysShutOnAFailedMuteBeforeAnyRoute)
{
    mute_.muteAnswer = std::unexpected(SourceError::MuteFailed);

    EXPECT_EQ(selector_.enter(), std::unexpected(SourceError::MuteFailed));
    EXPECT_EQ(log_, CallLog{Call::Mute});
}

}  // namespace
