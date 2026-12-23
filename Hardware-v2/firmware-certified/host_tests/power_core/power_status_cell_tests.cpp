// uses-cert: stamp-file GOLD 0FA2-4484-FBEA-C5D7
/// @file
/// Host tests of the status shared between the services and HTTP tasks.

#include <thread>

#include <gtest/gtest.h>

#include "power/power_status_cell.hpp"
#include "power_chapter_test_constants.hpp"

namespace {

using power::BatteryFitted;
using power::ChargerHealth;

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

// uses-cert: stamp GOLD F16A-7380-1068-9CA3
TEST(PowerStatusCell, GivesACopyOfTheLastRound)
{
    power::PowerStatusCell cell;
    cell.onRound(statusOf(ChargerHealth::Ok, BatteryFitted::Yes));
    EXPECT_EQ(cell.latest().charger, ChargerHealth::Ok);
    EXPECT_EQ(cell.latest().battery, BatteryFitted::Yes);
}

// uses-cert: stamp GOLD 6451-8523-CD52-C4C5
TEST(PowerStatusCell, NeverMixesTwoRoundsAcrossTasks)
{
    power::PowerStatusCell cell;
    std::thread writer{[&cell] {
        for (int round = 0; round < power_test::kConcurrentRounds; ++round) {
            cell.onRound(statusOf(ChargerHealth::Ok, BatteryFitted::Yes));
            cell.onRound(statusOf(ChargerHealth::Fault, BatteryFitted::No));
        }
    }};
    for (int read = 0; read < power_test::kConcurrentRounds; ++read) {
        const power::PowerStatus seen = cell.latest();
        if (seen.charger != ChargerHealth::Unknown) {
            EXPECT_EQ(seen.charger == ChargerHealth::Ok,
                      seen.battery == BatteryFitted::Yes);
        }
    }
    writer.join();
}
