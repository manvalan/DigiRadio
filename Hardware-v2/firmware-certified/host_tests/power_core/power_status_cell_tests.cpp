// uses-cert: stamp-file GOLD B04C-C3CA-0A52-BB7D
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
// uses-cert: stamp GOLD 3EDA-7495-D2E4-F9FE
power::ChargeDecision decisionOf(BatteryFitted fitted)
{
    const bool yes = fitted == BatteryFitted::Yes;
    return {.state = yes ? power::ChargeState::On : power::ChargeState::Off,
            .battery = fitted};
}

/// True when the status and the decision are of two different rounds.
// uses-cert: stamp GOLD 02C5-917C-8887-AB01
bool isMixed(const power::PowerReport& seen)
{
    const bool on = seen.charge.state == power::ChargeState::On;
    return (seen.status.charger == ChargerHealth::Ok) != on ||
        seen.status.battery != seen.charge.battery;
}

/// Two statuses a reader must never see mixed.
// uses-cert: stamp GOLD BC42-DB9E-7912-7FD2
power::PowerStatus statusOf(ChargerHealth health, BatteryFitted fitted)
{
    power::PowerStatus status;
    status.charger = health;
    status.battery = fitted;
    return status;
}

}  // namespace

// uses-cert: stamp GOLD 5052-7886-A336-36D5
TEST(PowerStatusCell, KnowsNothingBeforeTheFirstRound)
{
    const power::PowerStatusCell cell;
    EXPECT_EQ(cell.latest().charger, ChargerHealth::Unknown);
    EXPECT_FALSE(cell.latest().reading.has_value());
}

// uses-cert: stamp GOLD AF7A-FC89-CB3A-A111
TEST(PowerStatusCell, GivesACopyOfTheLastRound)
{
    power::PowerStatusCell cell;
    cell.onRound(statusOf(ChargerHealth::Ok, BatteryFitted::Yes), {});
    EXPECT_EQ(cell.latest().charger, ChargerHealth::Ok);
    EXPECT_EQ(cell.latest().battery, BatteryFitted::Yes);
}

// uses-cert: stamp GOLD 6B26-C3E3-8C64-2A2B
TEST(PowerStatusCell, HasNoReportBeforeTheFirstRound)
{
    const power::PowerStatusCell cell;
    EXPECT_FALSE(cell.report().has_value());
}

// uses-cert: stamp GOLD 5214-8A95-DB84-A231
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

// uses-cert: stamp GOLD 7477-14F5-C241-5865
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
