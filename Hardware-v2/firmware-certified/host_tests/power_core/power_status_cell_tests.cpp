// uses-cert: stamp-file GOLD 5D8E-FE26-ED51-A059
/// @file
/// Host tests of the status shared between the services and HTTP tasks.

#include <thread>

#include <gtest/gtest.h>

#include "power/power_status_cell.hpp"
#include "power_chapter_test_constants.hpp"

namespace {

using power::BatteryFitted;
using power::ChargerHealth;

/// The decision that goes with a status: on with a battery, off without.
// uses-cert: stamp GOLD 1402-C645-8BB0-C330
power::ChargeDecision decisionOf(BatteryFitted fitted)
{
    const bool yes = fitted == BatteryFitted::Yes;
    return {.state = yes ? power::ChargeState::On : power::ChargeState::Off,
            .battery = fitted};
}

/// True when the status and the decision are of two different rounds.
// uses-cert: stamp GOLD 6A67-8BE8-B972-D887
bool isMixed(const power::PowerReport& seen)
{
    const bool on = seen.charge.state == power::ChargeState::On;
    return (seen.status.charger == ChargerHealth::Ok) != on ||
        seen.status.battery != seen.charge.battery;
}

/// Two statuses a reader must never see mixed.
// uses-cert: stamp GOLD 7E56-4A0B-6AC9-99C8
power::PowerStatus statusOf(ChargerHealth health, BatteryFitted fitted)
{
    power::PowerStatus status;
    status.charger = health;
    status.battery = fitted;
    return status;
}

}  // namespace

// uses-cert: stamp GOLD A8ED-C4DA-1EF4-61C2
TEST(PowerStatusCell, KnowsNothingBeforeTheFirstRound)
{
    const power::PowerStatusCell cell;
    EXPECT_EQ(cell.latest().charger, ChargerHealth::Unknown);
    EXPECT_FALSE(cell.latest().reading.has_value());
}

// uses-cert: stamp GOLD 4008-8EFD-37E2-BBAD
TEST(PowerStatusCell, GivesACopyOfTheLastRound)
{
    power::PowerStatusCell cell;
    cell.onRound(statusOf(ChargerHealth::Ok, BatteryFitted::Yes), {});
    EXPECT_EQ(cell.latest().charger, ChargerHealth::Ok);
    EXPECT_EQ(cell.latest().battery, BatteryFitted::Yes);
}

// uses-cert: stamp GOLD 2D1A-E464-2B18-F16C
TEST(PowerStatusCell, HasNoReportBeforeTheFirstRound)
{
    const power::PowerStatusCell cell;
    EXPECT_FALSE(cell.report().has_value());
}

// uses-cert: stamp GOLD C78B-36B7-6942-260A
TEST(PowerStatusCell, NeverMixesTwoRoundsAcrossTasks)
{
    power::PowerStatusCell cell;
    std::thread writer{[&cell] {
        for (int round = 0; round < power_test::kConcurrentRounds; ++round) {
            cell.onRound(statusOf(ChargerHealth::Ok, BatteryFitted::Yes),
                         decisionOf(BatteryFitted::Yes));
            cell.onRound(statusOf(ChargerHealth::Fault, BatteryFitted::No),
                         decisionOf(BatteryFitted::No));
        }
    }};
    for (int read = 0; read < power_test::kConcurrentRounds; ++read) {
        const auto seen = cell.report();
        if (seen.has_value()) {
            EXPECT_FALSE(isMixed(*seen));
        }
    }
    writer.join();
}

// uses-cert: stamp GOLD BCE4-B460-1673-92AD
TEST(PowerStatusCell, CopiesTheBatteryStateWithTheRoundAcrossTasks)
{
    power::PowerStatusCell cell;
    cell.onBattery(power::BatteryState::Low);
    cell.onRound(statusOf(ChargerHealth::Ok, BatteryFitted::Yes), {});
    std::thread writer{[&cell] {
        for (int round = 0; round < power_test::kConcurrentRounds; ++round) {
            cell.onBattery(power::BatteryState::Critical);
            cell.onBattery(power::BatteryState::Low);
        }
    }};
    for (int read = 0; read < power_test::kConcurrentRounds; ++read) {
        const auto seen = cell.report().value();
        EXPECT_NE(seen.battery, power::BatteryState::Unknown);
        EXPECT_EQ(seen.status.charger, ChargerHealth::Ok);
    }
    writer.join();
}
