// uses-cert: stamp-file GOLD D276-AE00-2D72-6B96
/// @file
/// Tests of the source selection on fake ports.
#include <gtest/gtest.h>

#include <algorithm>
#include <expected>
#include <vector>

#include "source_selector_fixture.hpp"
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
using svc_test::kPowerUpSwitch;
using svc_test::kSwitchWithRewrite;
using svc_test::kWholeSwitch;
using svc_test::SourceSelectorFixture;

// uses-cert: stamp GOLD E0F4-6D55-8DA7-627C
TEST_F(SourceSelectorFixture, StartsOnTheInitialSourceWithoutCalls)
{
    EXPECT_EQ(selector_.current(), AudioSource::Fm);
    EXPECT_TRUE(log_.empty());
}

// uses-cert: stamp GOLD 9075-25F3-5105-96BC
TEST_F(SourceSelectorFixture, RefusesWithoutCallsWhileAnalogIsOff)
{
    analog_.on = false;

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::AnalogOff));
    EXPECT_EQ(selector_.current(), AudioSource::Fm);
    EXPECT_TRUE(log_.empty());
}

// uses-cert: stamp GOLD 85AB-E330-041B-3B65
TEST_F(SourceSelectorFixture, SwitchesMutedWithOneWaitBeforeTheRoute)
{
    routeInitialSource();
    EXPECT_TRUE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_EQ(log_, kWholeSwitch);
    EXPECT_EQ(route_.routed, std::vector<AudioSource>{AudioSource::Dab});
    EXPECT_EQ(wait_.waited,
              std::vector<core::Delay<core::ms>>{svc::kSourceMuteSettle});
    EXPECT_EQ(selector_.current(), AudioSource::Dab);
}

// uses-cert: stamp GOLD 09DD-3D5E-A916-7E3D
TEST_F(SourceSelectorFixture, SameSourceSucceedsWithoutCalls)
{
    routeInitialSource();
    EXPECT_TRUE(selector_.select(AudioSource::Fm).has_value());
    EXPECT_TRUE(log_.empty());
}

/// A failed mute may have half silenced the output: it is reopened at once
/// and the route is not touched.
// uses-cert: stamp GOLD A4D3-212D-5172-187A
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

// uses-cert: stamp GOLD 6389-26AC-23DC-99F8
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

// uses-cert: stamp GOLD 17C0-B25B-B0EE-76C1
TEST_F(SourceSelectorFixture, FailedUnmuteStillRecordsTheNewSource)
{
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::UnmuteFailed));
    EXPECT_EQ(selector_.current(), AudioSource::Dab);
}

/// After a failed unmute, selecting the same source again retries the
/// unmute, so the radio does not stay silent (Verifica PR 59, B1).
// uses-cert: stamp GOLD 913F-ADA0-C62D-BCC6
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
// uses-cert: stamp GOLD 2118-A872-84F4-D21D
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
// uses-cert: stamp GOLD DD7F-9073-1F39-2A5B
TEST_F(SourceSelectorFixture, SelectingTheUnroutedSourceRoutesIt)
{
    EXPECT_TRUE(selector_.select(AudioSource::Fm).has_value());
    EXPECT_EQ(log_, kPowerUpSwitch);
}

/// Sync makes no call while the analog supply is off.
// uses-cert: stamp GOLD 7A3F-B83B-411A-71C1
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
// uses-cert: stamp GOLD 24DE-CF69-2725-77C4
TEST_F(SourceSelectorFixture, SyncRoutesOncePerPowerOn)
{
    routeInitialSource();

    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_TRUE(log_.empty());
    analog_.epoch = analog_.epoch.next();
    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, kPowerUpSwitch);
}

/// Only a change of epoch matters, also towards one seen before.
// uses-cert: stamp GOLD 2542-D529-1F90-1A93
TEST_F(SourceSelectorFixture, SyncSeesAnyOtherEpoch)
{
    routeInitialSource();
    analog_.epoch = core::PowerEpoch::first();

    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, kPowerUpSwitch);
}

/// When neither route can be written the output is reopened all the same,
/// and sync tries again.
// uses-cert: stamp GOLD EA03-86B1-3FED-1DD0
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
// uses-cert: stamp GOLD B206-CC04-2687-6F43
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
// uses-cert: stamp GOLD E562-C596-EB78-F240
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
// uses-cert: stamp GOLD DC30-D0B1-5514-A93C
TEST_F(SourceSelectorFixture, AnUnavailableInitialSourceBecomesFm)
{
    svc::SourceSelector selector{ports(), AudioSource::Bluetooth};

    EXPECT_EQ(selector.current(), AudioSource::Fm);
    EXPECT_EQ(selector.lastRadio(), AudioSource::Fm);
}

/// The beep is a source like the others, but it is not a radio.
// uses-cert: stamp GOLD 51F4-40B8-DB43-0EBF
TEST_F(SourceSelectorFixture, TheBeepLeavesTheLastRadio)
{
    routeInitialSource();

    EXPECT_TRUE(selector_.select(AudioSource::Beep).has_value());
    EXPECT_EQ(route_.routed, std::vector<AudioSource>{AudioSource::Beep});
    EXPECT_EQ(selector_.lastRadio(), AudioSource::Fm);
}

/// The last radio is the band last selected with success.
// uses-cert: stamp GOLD D575-0050-5963-764C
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
// uses-cert: stamp GOLD FBC9-EBBE-64F8-F098
TEST_F(SourceSelectorFixture, TheLastRadioStartsFromTheInitialSource)
{
    EXPECT_EQ((svc::SourceSelector{ports(), AudioSource::Dab}.lastRadio()),
              AudioSource::Dab);
    EXPECT_EQ((svc::SourceSelector{ports(), AudioSource::Esp32}.lastRadio()),
              AudioSource::Fm);
}

/// The beep is never a stored source: a blob that holds it is refused.
// uses-cert: stamp GOLD CA62-220D-EA5C-F297
TEST(SourceSelectorStoredState, RefusesAStoredBeep)
{
    const auto state = svc::PlaybackState::create(
        std::nullopt, svc::kDefaultVolume, AudioSource::Beep);
    ASSERT_FALSE(state.has_value());
    EXPECT_EQ(state.error(), svc::PlaybackDecodeError::OutOfRange);
}

/// After a power-on the chosen volume, capped, is written before the sound
/// comes back.
// uses-cert: stamp GOLD B926-578E-329D-F2B8
TEST_F(SourceSelectorFixture, ReapplyCapsTheVolumeBeforeTheUnmute)
{
    routeInitialSource();
    chosen_.db = svc_test::kLoudVolumeDb;
    volume_.levelsDb.clear();

    EXPECT_TRUE(selector_.reapply().has_value());
    EXPECT_EQ(log_, kPowerUpSwitch);
    EXPECT_EQ(volume_.levelsDb,
              std::vector<core::VolumeLevel>{svc::kStartupVolumeMax});
}

/// A volume below the ceiling is written as it is.
// uses-cert: stamp GOLD B92D-92ED-519B-F631
TEST_F(SourceSelectorFixture, ReapplyKeepsASoftVolume)
{
    chosen_.db = svc_test::kSoftVolumeDb;

    EXPECT_TRUE(selector_.reapply().has_value());
    EXPECT_EQ(volume_.levelsDb,
              std::vector<core::VolumeLevel>{svc_test::kSoftVolumeDb});
}

/// Without the start-up volume the output stays muted until sync gets it.
// uses-cert: stamp GOLD 13B5-51C8-0B9F-4DD4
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
// uses-cert: stamp GOLD 141B-8CBD-EB3F-CC5A
TEST_F(SourceSelectorFixture, AFailedMuteStaysShutWhileTheVolumeIsDue)
{
    mute_.muteAnswer = std::unexpected(SourceError::MuteFailed);

    EXPECT_EQ(selector_.sync(), std::unexpected(SourceError::MuteFailed));
    EXPECT_EQ(log_, CallLog{Call::Mute});
}

/// Reapply needs the analog supply.
// uses-cert: stamp GOLD DFD9-78C0-58C3-ABCE
TEST_F(SourceSelectorFixture, ReapplyRefusesWhileAnalogIsOff)
{
    analog_.on = false;

    EXPECT_EQ(selector_.reapply(), std::unexpected(SourceError::AnalogOff));
    EXPECT_TRUE(log_.empty());
}

/// Standby mutes once, however many times it is asked.
// uses-cert: stamp GOLD E22D-2214-5CD5-BE6D
TEST_F(SourceSelectorFixture, EnteringStandbyTwiceMutesOnce)
{
    routeInitialSource();

    EXPECT_TRUE(selector_.enter().has_value());
    EXPECT_TRUE(selector_.enter().has_value());
    EXPECT_EQ(log_, CallLog{Call::Mute});
}

/// In standby the route changes but the output stays shut until leave.
// uses-cert: stamp GOLD 7E39-4C55-BE72-A3FF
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
// uses-cert: stamp GOLD B284-2E7A-BD01-E66E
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
// uses-cert: stamp GOLD 6A56-068A-4301-8E17
TEST_F(SourceSelectorFixture, StandbyRefusesWhileAnalogIsOff)
{
    analog_.on = false;

    EXPECT_EQ(selector_.enter(), std::unexpected(SourceError::AnalogOff));
    EXPECT_TRUE(log_.empty());
}

/// A failed mute leaves the radio out of standby and audible.
// uses-cert: stamp GOLD 9357-655B-9556-30D0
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
// uses-cert: stamp GOLD FEB4-20E0-DA4E-E661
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
// uses-cert: stamp GOLD D632-ACCE-9521-F4DC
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
// uses-cert: stamp GOLD A0B5-AA2B-EA5F-053D
TEST_F(SourceSelectorFixture, ANewPowerOnEndsStandby)
{
    routeInitialSource();
    ASSERT_TRUE(selector_.enter().has_value());
    analog_.epoch = analog_.epoch.next();
    log_.clear();

    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, kPowerUpSwitch);
}

}  // namespace

/// An unmute the chip refuses because the sound is held keeps its cause:
/// whoever left the standby learns that the sound is held, not that the
/// driver failed.
// uses-cert: stamp GOLD 6D61-EF39-26F0-C0DE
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
// uses-cert: stamp GOLD 4356-75F9-12B3-768C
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

/// After a refused leave nothing opens the output behind the standby: the
/// same source asked again sends no unmute.
// uses-cert: stamp GOLD 7DE2-DE62-4DB7-FB89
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
// uses-cert: stamp GOLD 434D-679E-F4E3-543D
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
