// uses-cert: stamp-file GOLD F785-E169-DBA2-DB40
/// @file
/// Tests of the source selection on fake ports.
#include <gtest/gtest.h>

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

/// The calls of a change that goes through.
const CallLog kWholeSwitch{Call::Mute, Call::Wait, Call::Route,
                           Call::Unmute};

/// The calls when the route is refused and the old one written back.
const CallLog kSwitchWithRewrite{Call::Mute, Call::Wait, Call::Route,
                                 Call::Route, Call::Unmute};

/// Fixture: a selector on FM over fake ports.
// uses-cert: stamp GOLD 3219-7404-09D8-2E1B
class SourceSelectorFixture : public ::testing::Test {
protected:
    CallLog log_;
    svc_test::FakeRoute route_{log_};
    svc_test::FakeMute mute_{log_};
    svc_test::FakeAnalog analog_;
    svc_test::FakeWait wait_{log_};
    const svc::SourcePorts ports_{route_, mute_, analog_, wait_};
    svc::SourceSelector selector_{ports_, AudioSource::Fm};

    /// Routes the initial source, then forgets the calls made.
    // uses-cert: stamp GOLD 54BC-82F8-0976-3B99
    void routeInitialSource()
    {
        ASSERT_TRUE(selector_.sync().has_value());
        log_.clear();
        route_.routed.clear();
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

// uses-cert: stamp GOLD DF48-1AF5-BE49-0E45
TEST_F(SourceSelectorFixture, SwitchesMutedWithOneWaitBeforeTheRoute)
{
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

// uses-cert: stamp GOLD C41C-53FF-F081-6E36
TEST_F(SourceSelectorFixture, FailedRouteUnmutesAndKeepsTheSource)
{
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
// uses-cert: stamp GOLD 948E-2359-AA20-AEB2
TEST_F(SourceSelectorFixture, SelectingTheUnroutedSourceRoutesIt)
{
    EXPECT_TRUE(selector_.select(AudioSource::Fm).has_value());
    EXPECT_EQ(log_, kWholeSwitch);
}

/// Sync makes no call while the analog supply is off.
// uses-cert: stamp GOLD 9F7E-DAB2-3BF8-62AD
TEST_F(SourceSelectorFixture, SyncWaitsForTheAnalogSupply)
{
    analog_.on = false;

    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_TRUE(log_.empty());
    analog_.on = true;
    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, kWholeSwitch);
}

/// A routed source is not routed again until the next power-on.
// uses-cert: stamp GOLD 3F52-F9F4-88A8-693B
TEST_F(SourceSelectorFixture, SyncRoutesOncePerPowerOn)
{
    routeInitialSource();

    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_TRUE(log_.empty());
    ++analog_.cycles;
    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, kWholeSwitch);
}

/// The count of power-ons may wrap around.
// uses-cert: stamp GOLD DC78-9E85-4C49-F442
TEST_F(SourceSelectorFixture, SyncSeesAWrappedPowerCount)
{
    analog_.cycles = svc_test::kLastPowerCycle;
    routeInitialSource();
    analog_.cycles = 0;

    EXPECT_TRUE(selector_.sync().has_value());
    EXPECT_EQ(log_, kWholeSwitch);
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
// uses-cert: stamp GOLD 07EB-E89A-CD78-2974
TEST_F(SourceSelectorFixture, AnUnavailableInitialSourceBecomesFm)
{
    svc::SourceSelector selector{ports_, AudioSource::Bluetooth};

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
// uses-cert: stamp GOLD 6E11-334C-7BBC-44C7
TEST_F(SourceSelectorFixture, TheLastRadioStartsFromTheInitialSource)
{
    EXPECT_EQ((svc::SourceSelector{ports_, AudioSource::Dab}.lastRadio()),
              AudioSource::Dab);
    EXPECT_EQ((svc::SourceSelector{ports_, AudioSource::Esp32}.lastRadio()),
              AudioSource::Fm);
}

/// The beep is never a stored source: a blob that holds it is refused.
// uses-cert: stamp GOLD 7D1F-5532-4181-19A7
TEST(SourceSelectorStoredState, RefusesAStoredBeep)
{
    const auto state = svc::PlaybackState::create(
        std::nullopt, svc::kDefaultVolumeDb, AudioSource::Beep);
    ASSERT_TRUE(state.has_value());

    EXPECT_EQ(svc::PlaybackCodec::decode(svc::PlaybackCodec::encode(*state)),
              std::unexpected(svc::PlaybackError::Corrupt));
}

}  // namespace
