// uses-cert: stamp-file GOLD 77BA-CD48-EB05-97EC
/// @file
/// Host tests of the end of the sleep timer over the real switch-off: the
/// radio goes off as after the stop of a person, on battery and on USB.

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "composition/sleep_off.hpp"
#include "idle_test_constants.hpp"
#include "listen_rig.hpp"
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

/// The analog supply as the sleep asks it.
// uses-cert: stamp GOLD 93E8-15D5-E997-0AC6
class DomainStatus final : public svc::IAnalogStatus {
public:
    // uses-cert: stamp GOLD D8C8-7BB5-B23E-9B6C
    explicit DomainStatus(const power::IAnalogControl& control) noexcept
        : control_{control}
    {
    }

    // uses-cert: stamp GOLD 2EA6-1979-6410-259A
    [[nodiscard]] bool analogOn() const override
    {
        return control_.state(kSettled).state != AnalogState::Off;
    }

    // uses-cert: stamp GOLD 16A3-15E6-6E60-6E91
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first();
    }

private:
    const power::IAnalogControl& control_;
};

/// The listening rig with the sleep on top.
// uses-cert: stamp GOLD 0EEB-9736-7E36-5232
struct SleepRig : ListenRig {
    DomainStatus status{domain.control};
    svc_test::FakeSleepBoard board{};
    svc::SleepDesk desk{status};
    svc::SleepOutput faded{board, ledger, status, memory.playback};
    composition::SleepOff ending{{starter, quiet}};
    svc::SleepRunner sleep{desk, faded, ending};

    /// A radio playing, its preference stored.
    // uses-cert: stamp GOLD B5B9-D6C0-256D-DFCA
    void playing()
    {
        control.log = &log;
        ASSERT_TRUE(play(kStation));
        starter.tick(kSettled);
        ASSERT_TRUE(listening());
    }

    /// One round of the sleep and of the sequence.
    // uses-cert: stamp GOLD A8E7-B36E-F3DD-C8A3
    void round(Ms time)
    {
        const core::Instant<core::ms> now{time};
        sleep.tick(now);
        quiet.tick(now);
    }

    /// Starts a sleep of two minutes at the start of the clock.
    // uses-cert: stamp GOLD 323D-A140-0CB2-BF85
    void startSleep()
    {
        ASSERT_TRUE(desk.request(svc::SleepStart{svc_test::kTwoMinutes}));
        round(Ms{0});
    }

    /// The time is up, then the mute has settled.
    // uses-cert: stamp GOLD 3D47-38DF-335C-5412
    void expire()
    {
        round(svc_test::kTwoMinutesMs);
        round(svc_test::kTwoMinutesMs + power::kQuietSettle);
    }

    // uses-cert: stamp GOLD 0CFE-90AC-3AE1-00AF
    [[nodiscard]] bool off()
    {
        return control.state(kLater).state == AnalogState::Off;
    }
};

}  // namespace

// uses-cert: stamp GOLD 86B8-8262-693D-E958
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

// uses-cert: stamp GOLD 1174-C90F-F6C5-2D18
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

// uses-cert: stamp GOLD E05B-9CB9-6D9F-4878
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

// uses-cert: stamp GOLD 0123-ADD7-3EC7-3CE7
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

// uses-cert: stamp GOLD D586-8E90-BF05-3E8B
TEST(SleepOff, AStartWithTheAnalogOffIsRefused)
{
    SleepRig rig;
    EXPECT_EQ(rig.desk.request(svc::SleepStart{svc_test::kTwoMinutes}).error(),
              svc::SleepRequestError::AnalogOff);
}
