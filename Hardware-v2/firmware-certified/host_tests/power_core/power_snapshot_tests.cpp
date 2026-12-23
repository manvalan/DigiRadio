// uses-cert: stamp-file GOLD EDB0-3A52-2C63-045F
/// @file
/// Host tests of the snapshot cell and of the "power" health member.

#include <atomic>
#include <cstdint>
#include <thread>

#include <gtest/gtest.h>

#include "power/power_health.hpp"
#include "power_core_test_constants.hpp"

namespace {

using power::ChargeState;
using power_test::kSnapshotRounds;

/// A snapshot whose fields all say the same thing: charging or not.
// uses-cert: stamp GOLD 23F4-61BA-B7CA-86CA
power::PowerSnapshot snapshotOf(power::BatteryFitted fitted)
{
    const bool yes = fitted == power::BatteryFitted::Yes;
    return {.status = {.battery = fitted},
            .charge = {.state = yes ? ChargeState::On : ChargeState::Off,
                       .reason = power::ChargeHoldReason::None,
                       .battery = fitted}};
}

/// True when the fields of two different ticks are mixed.
// uses-cert: stamp GOLD 3DE3-CD90-83CE-FC4A
bool isTorn(const power::PowerSnapshot& seen)
{
    const bool yes = seen.charge.battery == power::BatteryFitted::Yes;
    return seen.status.battery != seen.charge.battery ||
        (seen.charge.state == ChargeState::On) != yes;
}

/// Publishes the two snapshots in turn.
// uses-cert: stamp GOLD 0351-0946-B2C8-0BE1
void publishInTurn(power::PowerSnapshotCell& cell,
                   const std::atomic<bool>& stop)
{
    while (!stop.load()) {
        cell.publish(snapshotOf(power::BatteryFitted::Yes));
        cell.publish(snapshotOf(power::BatteryFitted::No));
    }
}

/// The text of the member, empty when there is none.
// uses-cert: stamp GOLD B227-C97B-B368-3C75
std::string textOf(const power::PowerHealth& health)
{
    const auto value = health.renderValue();
    return value ? std::string{value->text()} : std::string{};
}

}  // namespace

// uses-cert: stamp GOLD 3D43-8AB6-BB6B-4B8E
TEST(PowerSnapshotCell, AReaderNeverSeesTwoTicksMixed)
{
    power::PowerSnapshotCell cell;
    cell.publish(snapshotOf(power::BatteryFitted::No));
    std::atomic<bool> stop{false};
    std::thread writer{publishInTurn, std::ref(cell), std::cref(stop)};
    int torn = 0;
    for (int round = 0; round < kSnapshotRounds; ++round) {
        torn += isTorn(*cell.snapshot()) ? 1 : 0;
    }
    stop.store(true);
    writer.join();
    EXPECT_EQ(torn, 0);
}

// uses-cert: stamp GOLD 03A3-B38A-AAEB-6BCF
TEST(PowerHealth, IsNullBeforeTheFirstSnapshot)
{
    power::PowerHealth health;
    EXPECT_EQ(health.name().text(), "power");
    EXPECT_FALSE(health.renderValue().has_value());
}

// uses-cert: stamp GOLD 7C03-9E96-CAA0-CD7B
TEST(PowerHealth, WritesNullForWhatWasNotRead)
{
    power::PowerHealth health;
    health.cell().publish({});
    EXPECT_EQ(textOf(health), power_test::kUnreadPowerText);
}

// uses-cert: stamp GOLD FDBE-EB5D-9BA4-A816
TEST(PowerHealth, WritesTheChargeTheFaultsAndTheLevel)
{
    power::PowerHealth health;
    auto snapshot = snapshotOf(power::BatteryFitted::Yes);
    snapshot.charge.state = ChargeState::Off;
    snapshot.charge.reason = power::ChargeHoldReason::Fault;
    snapshot.status.chargerFaults = power::FaultReading{
        {}, power::FaultSet{power::kBatteryFaultBit}};
    snapshot.status.gauge = power::GaugePresence::Present;
    snapshot.status.level = power_test::kShownLevel;
    snapshot.status.source = power::InputSource::Adapter;
    health.cell().publish(snapshot);
    EXPECT_EQ(textOf(health), power_test::kFaultedPowerText);
}
