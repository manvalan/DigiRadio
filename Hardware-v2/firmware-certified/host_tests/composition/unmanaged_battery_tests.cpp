// uses-cert: stamp-file GOLD 8859-373A-3932-A5A3
/// @file
/// Host tests of the switch-off of a board without a gauge on battery,
/// over the real ordered switch-off.

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

#include "composition/unmanaged_battery_off.hpp"
#include "idle_test_constants.hpp"
#include "listen_rig.hpp"
#include "power/power_constants.hpp"
#include "power/power_status_cell.hpp"
#include "svc/station_constants.hpp"

namespace {

using listen_test::kSettled;
using power::AnalogState;
using power::GaugePresence;
using power::OffCause;

using Ms = core::Delay<core::ms>;
using Instant = core::Instant<core::ms>;
using namespace idle_test;

/// The station of these tests.
const svc::TuneTarget kStation{svc::kFmMin};
/// When the gauge has had all its time to answer.
const Instant kWindowOver{power::kGaugeStartWindow};
/// The last round before the minute on battery is over, counted from
/// the end of the window.
const Ms kJustShort = power::kUnmanagedOnBattery - kRound;

/// The listening rig with the unmanaged switch-off on top.
// uses-cert: stamp GOLD B527-1B80-9C60-B2A1
struct UnmanagedRig : listen_test::ListenRig {
    /// The charger readings.
    power::PowerStatusCell supply{};
    /// Whether the gauge answered.
    power::GaugeAtStart gauge{};
    /// The switch-off under test.
    composition::UnmanagedBatteryOff off{{gauge, supply}, quiet};

    /// Says where the charger is fed from.
    // uses-cert: stamp GOLD A608-8165-92AB-4D10
    void feed(power::InputSource source)
    {
        power::PowerStatus status{};
        status.reading = power::ChargerReading{.status = {}};
        status.reading->status.source = source;
        supply.onRound(status, power::ChargeDecision{});
    }

    /// A radio playing on battery, its gauge as given.
    // uses-cert: stamp GOLD C6F0-DD5D-B53E-E072
    void playing(GaugePresence presence)
    {
        feed(power::InputSource::None);
        gauge.observe(presence, kWindowOver);
        ASSERT_TRUE(play(kStation));
        starter.tick(kSettled);
        ASSERT_TRUE(listening());
    }

    /// Rounds kRound apart from the end of the window, both ends included.
    // uses-cert: stamp GOLD F07E-DBCE-0437-EC97
    void run(Ms from, Ms to)
    {
        for (Ms time = from; time <= to; time = time + kRound) {
            const Instant now = kWindowOver + time;
            quiet.tick(now);
            off.tick(now);
        }
    }

    /// The domain after the rounds.
    // uses-cert: stamp GOLD 1069-A653-0B41-5F20
    [[nodiscard]] AnalogState domain(Ms at) const
    {
        return control.state(kWindowOver + at).state;
    }
};

/// Long enough for the minute and for the mute to settle.
const Ms kWellAfter = power::kUnmanagedOnBattery + power::kQuietSettle +
    kFewRounds;

// uses-cert: stamp GOLD E409-5F83-AE6D-D976
TEST(UnmanagedBattery, MutesAfterAMinuteWithoutInput)
{
    UnmanagedRig rig;
    rig.playing(GaugePresence::Absent);
    const int writes = rig.preference.writes;
    rig.run(Ms{0}, kJustShort);
    EXPECT_FALSE(rig.quiet.stopping());
    EXPECT_NE(rig.domain(kJustShort), AnalogState::Off);
    rig.run(power::kUnmanagedOnBattery, kWellAfter);
    EXPECT_EQ(rig.domain(kWellAfter), AnalogState::Off);
    EXPECT_EQ(rig.quiet.lastOff(), OffCause::BatteryUnmanaged);
    EXPECT_EQ(rig.preference.writes, writes);
    EXPECT_TRUE(rig.listening());
}

// uses-cert: stamp GOLD DD15-EBD0-A1E5-B436
TEST(UnmanagedBattery, LeavesABoardWithAGaugeAlone)
{
    UnmanagedRig rig;
    rig.playing(GaugePresence::Present);
    rig.run(Ms{0}, kWellAfter);
    EXPECT_NE(rig.domain(kWellAfter), AnalogState::Off);
    EXPECT_EQ(rig.quiet.lastOff(), OffCause::None);
}

// uses-cert: stamp GOLD 497E-71EE-2B5C-D774
TEST(UnmanagedBattery, LeavesARadioOnUsbAlone)
{
    UnmanagedRig rig;
    rig.playing(GaugePresence::Absent);
    rig.feed(power::InputSource::Adapter);
    rig.run(Ms{0}, kWellAfter);
    EXPECT_NE(rig.domain(kWellAfter), AnalogState::Off);
}

// uses-cert: stamp GOLD F421-8B47-7890-2271
TEST(UnmanagedBattery, ActsOnceUntilTheInputComesBack)
{
    UnmanagedRig rig;
    rig.playing(GaugePresence::Absent);
    rig.run(Ms{0}, kWellAfter);
    ASSERT_EQ(rig.domain(kWellAfter), AnalogState::Off);
    ASSERT_TRUE(rig.play(kStation));
    const Ms again = kWellAfter + kWellAfter;
    rig.run(kWellAfter + kRound, again);
    EXPECT_NE(rig.domain(again), AnalogState::Off);
}

// uses-cert: stamp GOLD 8101-7F51-5EDE-9123
TEST(UnmanagedBattery, ActsAgainAfterTheInputCameAndWent)
{
    UnmanagedRig rig;
    rig.playing(GaugePresence::Absent);
    rig.run(Ms{0}, kWellAfter);
    ASSERT_TRUE(rig.play(kStation));
    rig.feed(power::InputSource::Adapter);
    rig.run(kWellAfter + kRound, kWellAfter + kFewRounds);
    rig.feed(power::InputSource::None);
    const Ms from = kWellAfter + kFewRounds + kRound;
    const Ms end = from + kWellAfter;
    rig.run(from, end);
    EXPECT_EQ(rig.domain(end), AnalogState::Off);
}

// uses-cert: stamp GOLD 4098-3A00-E865-38CB
TEST(UnmanagedBattery, YieldsToTheStopOfAPerson)
{
    UnmanagedRig rig;
    rig.playing(GaugePresence::Absent);
    rig.run(Ms{0}, kJustShort);
    // The person stops in the round where the minute ends.
    ASSERT_TRUE(rig.stopper.stop(commands::Channel::Http,
                                 kWindowOver + power::kUnmanagedOnBattery));
    rig.run(power::kUnmanagedOnBattery, kWellAfter);
    EXPECT_EQ(rig.quiet.lastOff(), OffCause::Person);
    EXPECT_FALSE(rig.listening());
}

}  // namespace
