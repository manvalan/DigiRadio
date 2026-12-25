// uses-cert: stamp-file GOLD C38A-2894-4E28-7AFD
/// @file
/// The change of source under each switch policy: what is common to the two
/// and what each does to the mute.
#include <gtest/gtest.h>

#include <expected>
#include <initializer_list>
#include <vector>

#include "source_selector_fakes.hpp"
#include "svc/source_constants.hpp"
#include "svc/source_selector.hpp"

namespace {

using svc::AudioSource;
using svc::SourceError;
using svc_test::Call;
using svc_test::CallLog;

using Sources = std::vector<AudioSource>;
using Waits = std::vector<core::Delay<core::ms>>;

/// The DSP program, which decides the policy of the change.
enum class Program { V5, V6 };

/// A selector over fake ports with the policy of one program.
// uses-cert: stamp GOLD 476A-4FC1-A8DB-1A97
class SwitchPolicy : public ::testing::TestWithParam<Program>,
                     protected svc_test::FakeBoard {
protected:
    /// The policy under test.
    // uses-cert: stamp GOLD B9C0-5838-E39D-3A62
    svc::ISwitchPolicy& policy()
    {
        if (GetParam() == Program::V5) {
            return around_;
        }
        return crossfade_;
    }

    /// The fake ports with that policy.
    // uses-cert: stamp GOLD D89F-F029-EFC1-75F5
    svc::SourcePorts switchingPorts()
    {
        return {route_,  mute_,   analog_, policy(),
                volume_, chosen_, profile_};
    }

    /// The calls of a change: the mute of v5 around what both do.
    // uses-cert: stamp GOLD E649-4325-9F32-EC9C
    CallLog framed(std::initializer_list<Call> inner) const
    {
        CallLog calls{inner};
        if (GetParam() == Program::V5) {
            calls.insert(calls.begin(), {Call::Mute, Call::Wait});
            calls.push_back(Call::Unmute);
        }
        return calls;
    }

    svc::Crossfade crossfade_;
    svc::SourceSelector selector_{switchingPorts(), AudioSource::Fm};
};

// uses-cert: stamp GOLD FAE6-5C29-A8DC-B939
TEST_P(SwitchPolicy, AChangeRoutesThenShapes)
{
    svc_test::routeAndForget(*this, selector_);

    EXPECT_TRUE(selector_.select(AudioSource::Dab).has_value());

    EXPECT_EQ(log_, framed({Call::Route, Call::Profile}));
    EXPECT_EQ(route_.routed, Sources{AudioSource::Dab});
    EXPECT_EQ(selector_.current(), AudioSource::Dab);
}

/// The only wait of the selector is the settling of the mute.
// uses-cert: stamp GOLD FC54-6C71-1F29-349B
TEST_P(SwitchPolicy, OnlyTheMuteIsWaitedFor)
{
    svc_test::routeAndForget(*this, selector_);

    EXPECT_TRUE(selector_.select(AudioSource::Dab).has_value());

    const Waits settle{svc::kSourceMuteSettle};
    EXPECT_EQ(wait_.waited,
              GetParam() == Program::V5 ? settle : Waits{});
}

// uses-cert: stamp GOLD 327D-4193-E56C-FF86
TEST_P(SwitchPolicy, TheStartUpVolumeIsSetBeforeTheFirstRoute)
{
    EXPECT_TRUE(selector_.sync().has_value());

    EXPECT_EQ(log_, framed({Call::Volume, Call::Route, Call::Profile}));
}

// uses-cert: stamp GOLD 483E-CD16-1450-4058
TEST_P(SwitchPolicy, AFailedVolumeRoutesNothing)
{
    volume_.answer = std::unexpected(svc::VolumeError::NotReady);

    EXPECT_EQ(selector_.sync(),
              std::unexpected(SourceError::VolumeFailed));

    CallLog expected = framed({Call::Volume});
    if (GetParam() == Program::V5) {
        expected.pop_back();
    }
    EXPECT_EQ(log_, expected);
}

// uses-cert: stamp GOLD 3B33-4FD7-A3AB-1100
TEST_P(SwitchPolicy, ARefusedRouteLeavesTheOldSourceSelected)
{
    svc_test::routeAndForget(*this, selector_);
    route_.refused = {AudioSource::Dab};

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::RouteFailed));

    EXPECT_EQ(log_, framed({Call::Route, Call::Route}));
    EXPECT_EQ(route_.routed,
              (Sources{AudioSource::Dab, AudioSource::Fm}));
    EXPECT_EQ(selector_.current(), AudioSource::Fm);
}

/// A route the held sound refuses is told as such. The old one is not
/// written again: the gate would refuse that too, and it was never left.
// uses-cert: stamp GOLD 3D63-E047-A1B5-EF07
TEST_P(SwitchPolicy, AHeldRouteIsReportedAndTheOldSourceStays)
{
    svc_test::routeAndForget(*this, selector_);
    route_.refused = {AudioSource::Dab};
    route_.cause = SourceError::HeldOta;
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::HeldOta));

    EXPECT_EQ(route_.routed, Sources{AudioSource::Dab});
    EXPECT_EQ(selector_.current(), AudioSource::Fm);
    route_.routed.clear();
    static_cast<void>(selector_.sync());
    EXPECT_EQ(route_.routed, Sources{});
}

/// A first route held is taken by the sync once the sound is free.
// uses-cert: stamp GOLD 1910-5538-A42B-A8B3
TEST_P(SwitchPolicy, AHeldFirstRouteIsTakenOnceReleased)
{
    route_.refused = {AudioSource::Fm};
    route_.cause = SourceError::HeldDspDownload;
    EXPECT_EQ(selector_.sync(),
              std::unexpected(SourceError::HeldDspDownload));
    route_.refused.clear();

    EXPECT_TRUE(selector_.sync().has_value());

    EXPECT_EQ(route_.routed, (Sources{AudioSource::Fm, AudioSource::Fm}));
}

// uses-cert: stamp GOLD AF34-C25F-76BF-5447
TEST_P(SwitchPolicy, WithNoRouteTakenSyncTriesAgain)
{
    svc_test::routeAndForget(*this, selector_);
    route_.refused = {AudioSource::Fm, AudioSource::Dab};
    EXPECT_FALSE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_EQ(log_, framed({Call::Route, Call::Route}));
    route_.refused.clear();
    log_.clear();

    EXPECT_TRUE(selector_.sync().has_value());

    EXPECT_EQ(log_, framed({Call::Route, Call::Profile}));
}

// uses-cert: stamp GOLD 07ED-94C6-8144-9630
TEST_P(SwitchPolicy, AFailedProfileKeepsTheNewSource)
{
    svc_test::routeAndForget(*this, selector_);
    profile_.answer = std::unexpected(SourceError::ProfileFailed);

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::ProfileFailed));

    EXPECT_EQ(log_, framed({Call::Route, Call::Profile}));
    EXPECT_EQ(selector_.current(), AudioSource::Dab);
}

/// Standby mutes under both, and a change inside it opens nothing.
// uses-cert: stamp GOLD E82A-94FE-4769-784F
TEST_P(SwitchPolicy, LeaveOpensWhatStandbyShut)
{
    svc_test::routeAndForget(*this, selector_);
    ASSERT_TRUE(selector_.enter().has_value());
    ASSERT_TRUE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_EQ(std::ranges::count(log_, Call::Unmute), 0);
    log_.clear();

    EXPECT_TRUE(selector_.leave().has_value());

    EXPECT_EQ(log_, CallLog{Call::Unmute});
}

INSTANTIATE_TEST_SUITE_P(Programs, SwitchPolicy,
                         ::testing::Values(Program::V5, Program::V6));

/// The selector of program v6 alone.
// uses-cert: stamp GOLD 6AC5-B432-DE6A-BBE9
class CrossfadeSwitch : public ::testing::Test,
                        protected svc_test::FakeBoard {
protected:
    svc::Crossfade crossfade_;
    svc::SourceSelector selector_{
        {route_, mute_, analog_, crossfade_, volume_, chosen_, profile_},
        AudioSource::Fm};
};

/// A mute port that would fail is never asked, so nothing fails with it.
// uses-cert: stamp GOLD 6C19-ABFE-BEB6-20FB
TEST_F(CrossfadeSwitch, AChangeNeverAsksTheMute)
{
    mute_.muteAnswer = std::unexpected(SourceError::MuteFailed);
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);

    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_TRUE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_TRUE(selector_.reapply().has_value());

    EXPECT_EQ(std::ranges::count(log_, Call::Mute), 0);
    EXPECT_EQ(std::ranges::count(log_, Call::Unmute), 0);
}

/// The route of standby's end is written first; a refusal is reported and
/// the output that standby shut is opened all the same.
// uses-cert: stamp GOLD 3BF5-53E5-CA17-F3BF
TEST_F(CrossfadeSwitch, ARefusedRouteOnLeaveStillOpens)
{
    ASSERT_TRUE(selector_.sync().has_value());
    ASSERT_TRUE(selector_.enter().has_value());
    route_.refused = {AudioSource::Fm, AudioSource::Dab};
    ASSERT_FALSE(selector_.select(AudioSource::Dab).has_value());
    log_.clear();

    EXPECT_EQ(selector_.leave(),
              std::unexpected(SourceError::RouteFailed));

    EXPECT_EQ(log_,
              (CallLog{Call::Route, Call::Route, Call::Unmute}));
}

/// An unmute that fails after standby is retried by sync.
// uses-cert: stamp GOLD 833E-F074-AB5E-467F
TEST_F(CrossfadeSwitch, AFailedUnmuteOnLeaveIsRetried)
{
    ASSERT_TRUE(selector_.sync().has_value());
    ASSERT_TRUE(selector_.enter().has_value());
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);
    EXPECT_EQ(selector_.leave(),
              std::unexpected(SourceError::UnmuteFailed));
    mute_.unmuteAnswer = svc_test::Answer{};
    log_.clear();

    EXPECT_TRUE(selector_.sync().has_value());

    EXPECT_EQ(log_, CallLog{Call::Unmute});
}

}  // namespace
