// uses-cert: stamp-file GOLD 52E5-AFD3-1201-3508
/// @file
/// Host tests of the end of the sleep timer over the real switch-off: the
/// radio goes off as after the stop of a person, on battery and on USB.

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "composition/sleep_off.hpp"
#include "idle_test_constants.hpp"
#include "listen_rig.hpp"
#include "person_command.hpp"
#include "sleep_fakes.hpp"
#include "svc/sleep_desk.hpp"
#include "svc/sleep_runner.hpp"
#include "svc/station_constants.hpp"

namespace {

using listen_test::kSettled;
using listen_test::ListenRig;
using power::AnalogState;
using power::OffCause;

using Ms = core::Delay<core::ms>;
using Calls = std::vector<std::string>;
using namespace idle_test;

/// The station of these tests.
const svc::TuneTarget kStation{svc::kFmMin};

/// The listening rig with the sleep on top.
// uses-cert: stamp GOLD 56F2-ECBE-8F73-C66D
struct SleepRig : ListenRig {
    svc_test::FakeSleepBoard board{};
    svc::SleepOutput faded{board, ledger, status, memory.playback};
    composition::SleepOff ending{{starter, quiet}};
    hold_test::FakeSoundHold fading;
    svc::SleepRunner sleep{desk, faded, ending, fading};

    /// A radio playing, its preference stored.
    // uses-cert: stamp GOLD 22DF-762E-6C1E-36EE
    void playing()
    {
        control.log = &log;
        ASSERT_TRUE(play(kStation));
        starter.tick(kSettled);
        ASSERT_TRUE(listening());
    }

    /// One round of the sleep and of the sequence.
    // uses-cert: stamp GOLD 2A0A-233E-D0B3-2A0A
    void round(Ms time)
    {
        const core::Instant<core::ms> now{time};
        sleep.tick(now);
        quiet.tick(now);
    }

    /// Starts a sleep of two minutes at the start of the clock.
    // uses-cert: stamp GOLD 96F6-F605-E541-FDB9
    void startSleep()
    {
        ASSERT_TRUE(desk.request(svc::SleepStart{svc_test::kTwoMinutes}));
        round(Ms{0});
    }

    /// The time is up, then the mute has settled.
    // uses-cert: stamp GOLD F8AF-A12B-D627-12C9
    void expire()
    {
        round(svc_test::kTwoMinutesMs);
        round(svc_test::kTwoMinutesMs + power::kQuietSettle);
    }

    /// The stop of a person, over HTTP.
    // uses-cert: stamp GOLD 1C46-152F-B2CF-A8FA
    [[nodiscard]] bool stop()
    {
        return stopper.stop(commands::Channel::Http, kSettled).has_value();
    }

    // uses-cert: stamp GOLD 06BE-AC54-D73B-B8CE
    [[nodiscard]] bool off()
    {
        return control.state(kLater).state == AnalogState::Off;
    }
};

}  // namespace

// uses-cert: stamp GOLD B133-D1B9-AD90-87FD
TEST(SleepOff, TheEndOfTheTimeSwitchesOffAndStaysOff)
{
    SleepRig rig;
    rig.playing();
    rig.startSleep();
    rig.expire();

    EXPECT_EQ(rig.log, (Calls{"mute", "off"}));
    EXPECT_TRUE(rig.off());
    EXPECT_FALSE(rig.listening());
    EXPECT_TRUE(rig.domain.latch.spent());
    EXPECT_EQ(rig.quiet.lastOff(), OffCause::Sleep);
}

// uses-cert: stamp GOLD 68D1-9165-78CE-93CE
TEST(SleepOff, ACancelledSleepLeavesTheRadioPlaying)
{
    SleepRig rig;
    rig.playing();
    rig.startSleep();
    ASSERT_TRUE(rig.desk.request(svc::SleepCancel{}));
    rig.round(Ms{1});
    rig.expire();

    EXPECT_EQ(rig.log, Calls{});
    EXPECT_FALSE(rig.off());
    EXPECT_TRUE(rig.listening());
}

// uses-cert: stamp GOLD C674-0DF6-DFAA-8FE2
TEST(SleepOff, APlayDuringTheTimerDoesNotCancelIt)
{
    SleepRig rig;
    rig.playing();
    rig.startSleep();
    ASSERT_TRUE(rig.play(kStation));
    rig.expire();

    EXPECT_TRUE(rig.off());
    EXPECT_FALSE(rig.listening());
}

// uses-cert: stamp GOLD FFBD-0CCD-9178-DB79
TEST(SleepOff, AStopOfAPersonCancelsTheTimer)
{
    SleepRig rig;
    rig.playing();
    rig.startSleep();
    ASSERT_TRUE(rig.stop());
    rig.round(Ms{1});
    EXPECT_EQ(rig.desk.status().phase, svc::SleepPhase::Idle);
    rig.quiet.tick(kQuiet);
    ASSERT_TRUE(rig.play(kStation));
    rig.log.clear();
    rig.expire();

    EXPECT_EQ(rig.log, Calls{});
    EXPECT_FALSE(rig.off());
}

// uses-cert: stamp GOLD BC0F-3DC9-7CF5-7E8E
TEST(SleepOff, AStopWithTheAnalogAlreadyOffCancelsTheTimer)
{
    SleepRig rig;
    rig.playing();
    rig.startSleep();
    ASSERT_TRUE(rig.stop());
    rig.quiet.tick(kQuiet);
    ASSERT_TRUE(rig.off());
    rig.round(Ms{1});
    ASSERT_TRUE(rig.play(kStation));
    rig.starter.tick(kSettled);
    rig.startSleep();
    ASSERT_TRUE(rig.control.turnOff(power_test::command()));
    ASSERT_TRUE(rig.stop());
    rig.round(Ms{2});

    EXPECT_EQ(rig.desk.status().phase, svc::SleepPhase::Idle);
}

// uses-cert: stamp GOLD 921D-36AA-4399-3CA9
TEST(SleepOff, AStopWithNoTimerChangesNothingOfTheSleep)
{
    SleepRig rig;
    rig.playing();
    ASSERT_TRUE(rig.stop());
    rig.round(Ms{1});

    EXPECT_EQ(rig.desk.status().phase, svc::SleepPhase::Idle);
    EXPECT_EQ(rig.board.state().log, std::vector<svc_test::Command>{});
    EXPECT_EQ(rig.log, Calls{"mute"});
}

// uses-cert: stamp GOLD E7A3-95C9-EE73-58EF
TEST(SleepOff, AStopDuringTheFadeKeepsTheOutputMuted)
{
    SleepRig rig;
    rig.playing();
    rig.startSleep();
    const Ms fading = svc_test::kTwoMinutesMs - Ms{1};
    rig.round(fading);
    ASSERT_EQ(rig.desk.status().phase, svc::SleepPhase::Fading);
    rig.board.state().log.clear();
    ASSERT_TRUE(rig.stop());
    // The sleep alone: the supplies are still up, only the mute holds.
    rig.sleep.tick(core::Instant<core::ms>{fading});

    EXPECT_EQ(rig.log, Calls{"mute"});
    EXPECT_EQ(rig.board.state().log.size(), 1U);
    EXPECT_EQ(rig.desk.status().phase, svc::SleepPhase::Idle);
}

// uses-cert: stamp GOLD E9EB-45E8-14B0-00DD
TEST(SleepOff, ADomainStillSettlingNeverStoresOn)
{
    SleepRig rig;
    rig.control.log = &rig.log;
    ASSERT_TRUE(rig.play(kStation));
    rig.ending.sleepEnded(listen_test::kAsked);
    rig.starter.tick(kSettled);
    EXPECT_EQ(rig.preference.writes, 0);
    rig.quiet.tick(kQuiet);

    EXPECT_TRUE(rig.off());
    EXPECT_FALSE(rig.listening());
}

// uses-cert: stamp GOLD 823F-CBF6-6605-3B2C
TEST(SleepOff, AStartWithTheAnalogOffIsRefused)
{
    SleepRig rig;
    EXPECT_EQ(rig.desk.request(svc::SleepStart{svc_test::kTwoMinutes}).error(),
              svc::SleepRequestError::AnalogOff);
}
