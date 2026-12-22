// uses-cert: stamp-file GOLD 888F-DAEE-3907-AFFA
/// @file
/// Tests of the source selection on fake ports.
#include <gtest/gtest.h>

#include <algorithm>
#include <expected>
#include <vector>

#include "source_selector_fakes.hpp"
#include "source_test_constants.hpp"
#include "svc/playback_codec.hpp"
#include "svc/playback_constants.hpp"
#include "svc/source_constants.hpp"
#include "svc/source_selector.hpp"

namespace {

using svc::AudioSource;
using svc::SourceError;
using svc_test::Answer;
using svc_test::Call;
using svc_test::CallLog;

/// The calls of the first change after a power-on.
const CallLog kPowerUpSwitch{Call::Mute,  Call::Wait,  Call::Volume,
                             Call::Route, Call::Unmute};

/// The calls of a change that goes through.
const CallLog kWholeSwitch{Call::Mute, Call::Wait, Call::Route,
                           Call::Unmute};

/// The calls when the route is refused and the old one written back.
const CallLog kSwitchWithRewrite{Call::Mute, Call::Wait, Call::Route,
                                 Call::Route, Call::Unmute};

/// Fixture: a selector on FM over fake ports.
// uses-cert: stamp GOLD 4155-0747-52B8-A4CD
class SourceSelectorFixture : public ::testing::Test,
                              protected svc_test::FakeBoard {
protected:
    svc::SourceSelector selector_{ports(), AudioSource::Fm};

    /// Routes the initial source, then forgets the calls made.
    // uses-cert: stamp GOLD 09BE-C2E6-C283-B6D8
    void routeInitialSource()
    {
        ASSERT_TRUE(selector_.sync().has_value());
        log_.clear();
        route_.routed.clear();
        wait_.waitedMs.clear();
    }
};

// uses-cert: stamp GOLD BBD2-27D7-4F79-9BDB
TEST_F(SourceSelectorFixture, StartsOnTheInitialSourceWithoutCalls)
{
    EXPECT_EQ(selector_.current(), AudioSource::Fm);
    EXPECT_TRUE(log_.empty());
}

// uses-cert: stamp GOLD 0C4F-8288-D542-372E
TEST_F(SourceSelectorFixture, RefusesWithoutCallsWhileAnalogIsOff)
{
    analog_.on = false;

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::AnalogOff));
    EXPECT_EQ(selector_.current(), AudioSource::Fm);
    EXPECT_TRUE(log_.empty());
}

// uses-cert: stamp GOLD C7BE-F886-ED3D-535D
TEST_F(SourceSelectorFixture, SwitchesMutedWithOneWaitBeforeTheRoute)
{
    routeInitialSource();
    EXPECT_TRUE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_EQ(log_, kWholeSwitch);
    EXPECT_EQ(route_.routed, std::vector<AudioSource>{AudioSource::Dab});
    EXPECT_EQ(wait_.waitedMs,
              std::vector<std::uint32_t>{svc::kSourceMuteSettleMs});
    EXPECT_EQ(selector_.current(), AudioSource::Dab);
}

// uses-cert: stamp GOLD 4CFD-D7A8-8C6F-342D
TEST_F(SourceSelectorFixture, SameSourceSucceedsWithoutCalls)
{
    routeInitialSource();
    EXPECT_TRUE(selector_.select(AudioSource::Fm).has_value());
    EXPECT_TRUE(log_.empty());
}

/// A failed mute may have half silenced the output: it is reopened at once
/// and the route is not touched.
// uses-cert: stamp GOLD 45D2-2C01-3D1C-5C4F
TEST_F(SourceSelectorFixture, FailedMuteReopensAtOnceWithoutRouting)
{
    routeInitialSource();
    mute_.muteAnswer = std::unexpected(SourceError::MuteFailed);

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::MuteFailed));
    EXPECT_EQ(log_, (CallLog{Call::Mute, Call::Unmute}));
    EXPECT_EQ(selector_.current(), AudioSource::Fm);
    log_.clear();
    EXPECT_TRUE(selector_.select(AudioSource::Fm).has_value());
    EXPECT_TRUE(log_.empty());
}

// uses-cert: stamp GOLD 9C29-2D70-D178-BA4C
TEST_F(SourceSelectorFixture, FailedRouteUnmutesAndKeepsTheSource)
{
    routeInitialSource();
    route_.refused = {AudioSource::Dab};

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::RouteFailed));
    EXPECT_EQ(log_, kSwitchWithRewrite);
    EXPECT_EQ(route_.routed, (std::vector<AudioSource>{AudioSource::Dab,
                                                       AudioSource::Fm}));
    EXPECT_EQ(selector_.current(), AudioSource::Fm);
}

// uses-cert: stamp GOLD F78B-F584-617D-DE9C
TEST_F(SourceSelectorFixture, FailedUnmuteStillRecordsTheNewSource)
{
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::UnmuteFailed));
    EXPECT_EQ(selector_.current(), AudioSource::Dab);
}

/// After a failed unmute, selecting the same source again retries the
/// unmute, so the radio does not stay silent (Verifica PR 59, B1).
// uses-cert: stamp GOLD 192B-F725-A1B4-F369
TEST_F(SourceSelectorFixture, SameSourceRetriesAFailedUnmute)
{
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);
    EXPECT_FALSE(selector_.select(AudioSource::Dab).has_value());
    mute_.unmuteAnswer = Answer{};
    log_.clear();

    EXPECT_TRUE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_EQ(log_, (CallLog{Call::Unmute}));
    log_.clear();
    EXPECT_TRUE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_TRUE(log_.empty());
}

/// When mute and unmute both fail, the next selection of the same source
/// tries to unmute again.
// uses-cert: stamp GOLD 90A6-BABA-9E54-C502
TEST_F(SourceSelectorFixture, SameSourceUnmutesWhenTheReopeningFailed)
{
    routeInitialSource();
    mute_.muteAnswer = std::unexpected(SourceError::MuteFailed);
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);
    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::MuteFailed));
    mute_.unmuteAnswer = Answer{};
    log_.clear();

    EXPECT_TRUE(selector_.select(AudioSource::Fm).has_value());
    EXPECT_EQ(log_, (CallLog{Call::Unmute}));
}

/// The initial source was never routed: selecting it routes it.
// uses-cert: stamp GOLD 9CA5-6BC4-7363-B2FA
TEST_F(SourceSelectorFixture, SelectingTheUnroutedSourceRoutesIt)
{
    EXPECT_TRUE(selector_.select(AudioSource::Fm).has_value());
    EXPECT_EQ(log_, kPowerUpSwitch);
}

/// Sync makes no call while the analog supply is off.
// uses-cert: stamp GOLD 7411-9F56-4992-6F83
TEST_F(SourceSelectorFixture, SyncWaitsForTheAnalogSupply)
{
    analog_.on = false;

    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_TRUE(log_.empty());
    analog_.on = true;
    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, kPowerUpSwitch);
}

/// A routed source is not routed again until the next power-on.
// uses-cert: stamp GOLD 576E-76F5-5733-3766
TEST_F(SourceSelectorFixture, SyncRoutesOncePerPowerOn)
{
    routeInitialSource();

    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_TRUE(log_.empty());
    analog_.cycles = analog_.cycles.next();
    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, kPowerUpSwitch);
}

/// A count that wraps back to the first epoch is still a change.
// uses-cert: stamp GOLD 62D1-A094-F7D1-0F26
TEST_F(SourceSelectorFixture, SyncSeesAWrappedPowerCount)
{
    analog_.cycles = core::PowerEpoch::first().next();
    routeInitialSource();
    analog_.cycles = core::PowerEpoch::first();

    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, kPowerUpSwitch);
}

/// When neither route can be written the output is reopened all the same,
/// and sync tries again.
// uses-cert: stamp GOLD 5F5F-66C4-232A-6D7E
TEST_F(SourceSelectorFixture, SyncRetriesWhenBothRoutesFailed)
{
    routeInitialSource();
    route_.refused = {AudioSource::Fm, AudioSource::Esp32};

    EXPECT_EQ(selector_.select(AudioSource::Esp32),
              std::unexpected(SourceError::RouteFailed));
    EXPECT_EQ(log_, kSwitchWithRewrite);
    route_.refused.clear();
    log_.clear();
    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, kWholeSwitch);
}

/// Sync retries only the unmute of an output left muted.
// uses-cert: stamp GOLD 0E5F-A53E-6F19-F2D2
TEST_F(SourceSelectorFixture, SyncRetriesAFailedUnmute)
{
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);
    EXPECT_FALSE(selector_.sync().has_value());
    mute_.unmuteAnswer = Answer{};
    log_.clear();

    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, CallLog{Call::Unmute});
}

/// The BT1058 is an output: Bluetooth cannot be listened to.
// uses-cert: stamp GOLD 097F-58F7-F088-7CFA
TEST_F(SourceSelectorFixture, BluetoothIsUnavailableWithoutCalls)
{
    EXPECT_EQ(selector_.select(AudioSource::Bluetooth),
              std::unexpected(SourceError::Unavailable));
    analog_.on = false;
    EXPECT_EQ(selector_.select(AudioSource::Bluetooth),
              std::unexpected(SourceError::Unavailable));
    EXPECT_EQ(selector_.current(), AudioSource::Fm);
    EXPECT_TRUE(log_.empty());
}

/// A selector cannot start on a source that cannot be selected.
// uses-cert: stamp GOLD D90B-F96F-7586-1406
TEST_F(SourceSelectorFixture, AnUnavailableInitialSourceBecomesFm)
{
    svc::SourceSelector selector{ports(), AudioSource::Bluetooth};

    EXPECT_EQ(selector.current(), AudioSource::Fm);
    EXPECT_EQ(selector.lastRadio(), AudioSource::Fm);
}

/// The beep is a source like the others, but it is not a radio.
// uses-cert: stamp GOLD B40E-36B2-C014-1E7B
TEST_F(SourceSelectorFixture, TheBeepLeavesTheLastRadio)
{
    routeInitialSource();

    EXPECT_TRUE(selector_.select(AudioSource::Beep).has_value());
    EXPECT_EQ(route_.routed, std::vector<AudioSource>{AudioSource::Beep});
    EXPECT_EQ(selector_.lastRadio(), AudioSource::Fm);
}

/// The last radio is the band last selected with success.
// uses-cert: stamp GOLD 2D60-931C-1EA6-3411
TEST_F(SourceSelectorFixture, TheLastRadioFollowsFmAndDabOnly)
{
    EXPECT_TRUE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_TRUE(selector_.select(AudioSource::Esp32).has_value());
    EXPECT_EQ(selector_.lastRadio(), AudioSource::Dab);
    route_.refused = {AudioSource::Fm};
    EXPECT_FALSE(selector_.select(AudioSource::Fm).has_value());
    EXPECT_EQ(selector_.lastRadio(), AudioSource::Dab);
}

/// The initial radio is the last radio; otherwise FM is.
// uses-cert: stamp GOLD EBE5-D865-006D-A93F
TEST_F(SourceSelectorFixture, TheLastRadioStartsFromTheInitialSource)
{
    EXPECT_EQ((svc::SourceSelector{ports(), AudioSource::Dab}.lastRadio()),
              AudioSource::Dab);
    EXPECT_EQ((svc::SourceSelector{ports(), AudioSource::Esp32}.lastRadio()),
              AudioSource::Fm);
}

/// The beep is never a stored source: a blob that holds it is refused.
// uses-cert: stamp GOLD 0155-39C6-F4F9-4556
TEST(SourceSelectorStoredState, RefusesAStoredBeep)
{
    const auto state = svc::PlaybackState::create(
        std::nullopt, svc::kDefaultVolumeDb, AudioSource::Beep);
    ASSERT_FALSE(state.has_value());
    EXPECT_EQ(state.error(), svc::PlaybackDecodeError::OutOfRange);
}

/// After a power-on the chosen volume, capped, is written before the sound
/// comes back.
// uses-cert: stamp GOLD 366D-CD61-AB7D-9B6E
TEST_F(SourceSelectorFixture, ReapplyCapsTheVolumeBeforeTheUnmute)
{
    routeInitialSource();
    chosen_.db = svc_test::kLoudVolumeDb;
    volume_.levelsDb.clear();

    EXPECT_TRUE(selector_.reapply().has_value());
    EXPECT_EQ(log_, kPowerUpSwitch);
    EXPECT_EQ(volume_.levelsDb,
              std::vector<int>{svc::kStartupVolumeMaxDb});
}

/// A volume below the ceiling is written as it is.
// uses-cert: stamp GOLD 894A-2489-D43D-C125
TEST_F(SourceSelectorFixture, ReapplyKeepsASoftVolume)
{
    chosen_.db = svc_test::kSoftVolumeDb;

    EXPECT_TRUE(selector_.reapply().has_value());
    EXPECT_EQ(volume_.levelsDb, std::vector<int>{svc_test::kSoftVolumeDb});
}

/// Without the start-up volume the output stays muted until sync gets it.
// uses-cert: stamp GOLD 0326-48EE-CB6C-82CF
TEST_F(SourceSelectorFixture, AFailedVolumeNeverUnmutes)
{
    volume_.answer = std::unexpected(svc::VolumeError::NotReady);

    EXPECT_EQ(selector_.reapply(),
              std::unexpected(SourceError::VolumeFailed));
    EXPECT_EQ(log_, (CallLog{Call::Mute, Call::Wait, Call::Volume}));
    volume_.answer = {};
    log_.clear();
    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, kPowerUpSwitch);
}

/// A failed mute does not reopen an output whose volume is still to set.
// uses-cert: stamp GOLD 4EFE-82DA-0480-7EBA
TEST_F(SourceSelectorFixture, AFailedMuteStaysShutWhileTheVolumeIsDue)
{
    mute_.muteAnswer = std::unexpected(SourceError::MuteFailed);

    EXPECT_EQ(selector_.sync(), std::unexpected(SourceError::MuteFailed));
    EXPECT_EQ(log_, CallLog{Call::Mute});
}

/// Reapply needs the analog supply.
// uses-cert: stamp GOLD 5705-1670-9C55-993C
TEST_F(SourceSelectorFixture, ReapplyRefusesWhileAnalogIsOff)
{
    analog_.on = false;

    EXPECT_EQ(selector_.reapply(), std::unexpected(SourceError::AnalogOff));
    EXPECT_TRUE(log_.empty());
}

/// Standby mutes once, however many times it is asked.
// uses-cert: stamp GOLD 9A9D-AEEE-F2E4-EB4D
TEST_F(SourceSelectorFixture, EnteringStandbyTwiceMutesOnce)
{
    routeInitialSource();

    EXPECT_TRUE(selector_.enter().has_value());
    EXPECT_TRUE(selector_.enter().has_value());
    EXPECT_EQ(log_, CallLog{Call::Mute});
}

/// In standby the route changes but the output stays shut until leave.
// uses-cert: stamp GOLD D509-C140-5CCC-2B3E
TEST_F(SourceSelectorFixture, NothingUnmutesInStandbyUntilLeave)
{
    routeInitialSource();
    ASSERT_TRUE(selector_.enter().has_value());
    log_.clear();

    EXPECT_TRUE(selector_.select(AudioSource::Esp32).has_value());
    EXPECT_TRUE(selector_.select(AudioSource::Esp32).has_value());
    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_TRUE(selector_.reapply().has_value());
    EXPECT_EQ(std::ranges::count(log_, Call::Unmute), 0);
    log_.clear();
    EXPECT_TRUE(selector_.leave().has_value());
    EXPECT_EQ(log_, CallLog{Call::Unmute});
}

/// A refused route in standby does not reopen the output either.
// uses-cert: stamp GOLD 0F3F-D08F-BB08-C7B3
TEST_F(SourceSelectorFixture, ARefusedRouteInStandbyStaysShut)
{
    routeInitialSource();
    ASSERT_TRUE(selector_.enter().has_value());
    route_.refused = {AudioSource::Fm, AudioSource::Dab};

    EXPECT_FALSE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_EQ(std::ranges::count(log_, Call::Unmute), 0);
    route_.refused.clear();
    log_.clear();
    EXPECT_TRUE(selector_.leave().has_value());
    EXPECT_EQ(log_, kWholeSwitch);
}

/// Standby needs the analog supply.
// uses-cert: stamp GOLD B3CD-D5A4-1284-2849
TEST_F(SourceSelectorFixture, StandbyRefusesWhileAnalogIsOff)
{
    analog_.on = false;

    EXPECT_EQ(selector_.enter(), std::unexpected(SourceError::AnalogOff));
    EXPECT_TRUE(log_.empty());
}

/// A failed mute leaves the radio out of standby and audible.
// uses-cert: stamp GOLD D61E-E02E-B836-789B
TEST_F(SourceSelectorFixture, AFailedMuteDoesNotEnterStandby)
{
    routeInitialSource();
    mute_.muteAnswer = std::unexpected(SourceError::MuteFailed);

    EXPECT_EQ(selector_.enter(), std::unexpected(SourceError::MuteFailed));
    EXPECT_EQ(log_, (CallLog{Call::Mute, Call::Unmute}));
    log_.clear();
    EXPECT_TRUE(selector_.leave().has_value());
    EXPECT_TRUE(log_.empty());
}

/// An unmute that fails on leave is retried.
// uses-cert: stamp GOLD 308B-EC63-222E-1CB3
TEST_F(SourceSelectorFixture, LeaveReportsAFailedUnmuteAndSyncRetries)
{
    routeInitialSource();
    ASSERT_TRUE(selector_.enter().has_value());
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);

    EXPECT_EQ(selector_.leave(),
              std::unexpected(SourceError::UnmuteFailed));
    mute_.unmuteAnswer = Answer{};
    log_.clear();
    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, CallLog{Call::Unmute});
}

/// Leaving with the supply off calls nothing; the source is routed again
/// when the supply is back.
// uses-cert: stamp GOLD 3928-4AF5-363A-3203
TEST_F(SourceSelectorFixture, LeaveWithAnalogOffRoutesAgainLater)
{
    routeInitialSource();
    ASSERT_TRUE(selector_.enter().has_value());
    analog_.on = false;
    log_.clear();

    EXPECT_TRUE(selector_.leave().has_value());
    EXPECT_TRUE(log_.empty());
    analog_.on = true;
    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, kWholeSwitch);
}

/// A new power-on ends standby: the radio comes back audible.
// uses-cert: stamp GOLD 294D-53D2-F16A-7AB3
TEST_F(SourceSelectorFixture, ANewPowerOnEndsStandby)
{
    routeInitialSource();
    ASSERT_TRUE(selector_.enter().has_value());
    analog_.cycles = analog_.cycles.next();
    log_.clear();

    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, kPowerUpSwitch);
}

}  // namespace
