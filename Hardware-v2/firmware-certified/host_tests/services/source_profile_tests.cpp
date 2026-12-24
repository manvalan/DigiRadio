// uses-cert: stamp-file GOLD 8DFF-92D3-D9B6-7429
/// @file
/// Tests of the profile inside the change of source.
#include <gtest/gtest.h>

#include <expected>
#include <vector>

#include "source_selector_fixture.hpp"

namespace {

using svc::AudioSource;
using svc::SourceError;
using svc_test::Answer;
using svc_test::Call;
using svc_test::CallLog;
using svc_test::kPowerUpSwitch;
using svc_test::kWholeSwitch;
using svc_test::SourceSelectorFixture;

/// The profile of the new source is applied after the route, muted.
// uses-cert: stamp GOLD 80C6-C3C1-B005-B0D5
TEST_F(SourceSelectorFixture, AppliesTheProfileOfTheNewSource)
{
    routeInitialSource();
    profile_.applied.clear();

    EXPECT_TRUE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_EQ(log_, kWholeSwitch);
    EXPECT_EQ(profile_.applied,
              std::vector<AudioSource>{AudioSource::Dab});
}

/// A profile that fails does not leave the radio silent; selecting the
/// source again runs the whole sequence, and sync does not.
// uses-cert: stamp GOLD 5C23-1E54-6F3F-8207
TEST_F(SourceSelectorFixture, AFailedProfileUnmutesAndIsRetriedBySelect)
{
    routeInitialSource();
    profile_.answer = std::unexpected(SourceError::ProfileFailed);

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::ProfileFailed));
    EXPECT_EQ(log_, kWholeSwitch);
    EXPECT_EQ(selector_.current(), AudioSource::Dab);
    log_.clear();
    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_TRUE(log_.empty());
    profile_.answer = {};
    EXPECT_TRUE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_EQ(log_, kWholeSwitch);
    log_.clear();
    EXPECT_TRUE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_TRUE(log_.empty());
}

/// Sync still reopens an output left muted while the profile is pending.
// uses-cert: stamp GOLD 07A3-74A4-1456-B765
TEST_F(SourceSelectorFixture, SyncRetriesTheUnmuteWithAPendingProfile)
{
    routeInitialSource();
    profile_.answer = std::unexpected(SourceError::ProfileFailed);
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::UnmuteFailed));
    mute_.unmuteAnswer = Answer{};
    log_.clear();
    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, CallLog{Call::Unmute});
}

/// A refused route writes the old source back and leaves its profile alone.
// uses-cert: stamp GOLD 926A-65BF-B53C-43A8
TEST_F(SourceSelectorFixture, ARefusedRouteAppliesNoProfile)
{
    routeInitialSource();
    profile_.applied.clear();
    route_.refused = {AudioSource::Dab};

    EXPECT_FALSE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_TRUE(profile_.applied.empty());
}

/// A DSP just powered that refuses the new source still gets the profile of
/// the source written back.
// uses-cert: stamp GOLD 3B6B-88B8-BB38-9467
TEST_F(SourceSelectorFixture, ARefusedRouteAfterPowerOnShapesTheOldSource)
{
    route_.refused = {AudioSource::Dab};

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::RouteFailed));
    EXPECT_EQ(profile_.applied, std::vector<AudioSource>{AudioSource::Fm});
}

/// With both routes refused there is nothing to shape.
// uses-cert: stamp GOLD C32B-958D-A9F2-0595
TEST_F(SourceSelectorFixture, NoProfileWhileNoRouteIsWritten)
{
    route_.refused = {AudioSource::Fm, AudioSource::Dab};

    EXPECT_FALSE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_TRUE(profile_.applied.empty());
}

/// In standby the profile is applied and the output stays shut.
// uses-cert: stamp GOLD 528C-9023-D724-022C
TEST_F(SourceSelectorFixture, InStandbyTheProfileIsAppliedMuted)
{
    routeInitialSource();
    ASSERT_TRUE(selector_.enter().has_value());
    log_.clear();

    EXPECT_TRUE(selector_.select(AudioSource::Esp32).has_value());
    EXPECT_EQ(log_, (CallLog{Call::Mute, Call::Wait, Call::Route,
                             Call::Profile}));
}

/// Reapply writes the profile again, before the unmute.
// uses-cert: stamp GOLD 7878-0228-64F8-7EEF
TEST_F(SourceSelectorFixture, ReapplyWritesTheProfileAgain)
{
    routeInitialSource();
    profile_.applied.clear();

    EXPECT_TRUE(selector_.reapply().has_value());
    EXPECT_EQ(log_, kPowerUpSwitch);
    EXPECT_EQ(profile_.applied, std::vector<AudioSource>{AudioSource::Fm});
}

}  // namespace
