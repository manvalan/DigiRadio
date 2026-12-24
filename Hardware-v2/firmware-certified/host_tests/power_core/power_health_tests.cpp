// uses-cert: stamp-file GOLD F673-0382-53FF-4D4C
/// @file
/// Host tests of the "power" health member.

#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "fake_analog_ports.hpp"
#include "fake_battery_fitment.hpp"
#include "fake_gpio_pin.hpp"
#include "fake_i2c_bus.hpp"
#include "core/monotonic_clock.hpp"
#include "power/charge_keeper.hpp"
#include "power/power_health.hpp"
#include "power/power_monitor.hpp"
#include "power_chapter_test_constants.hpp"
#include "recording_i2c_bus.hpp"
#include "power_core_test_constants.hpp"

namespace {

using power::ChargeHoldReason;
using power::ChargeState;

/// The text of the member, empty when there is none.
// uses-cert: stamp GOLD 7B1F-F24E-7004-78F2
std::string textOf(const power::PowerHealth& health)
{
    const auto value = health.renderValue();
    return value ? std::string{value->text()} : std::string{};
}

/// A status with a declared battery and a charger that answered.
// uses-cert: stamp GOLD 2623-75D2-4AFC-36C6
power::PowerStatus readStatus(power::FaultSet present,
                              power::VbusPresence vbus)
{
    power::PowerStatus status;
    status.battery = power::BatteryFitted::Yes;
    status.reading = power::ChargerReading{
        {power::ChargePhase::NotCharging, power::InputPower::NotGood,
         {{}, present}},
        vbus};
    return status;
}

/// The fake buses and alert line a monitor watches.
// uses-cert: stamp GOLD 4C4B-F93A-01BD-40B6
struct FakeBoard {
    power_test::RecordingI2cBus bus;
    platform_test::FakeI2cBus gaugeBus;
    platform_test::FakeGpioPin pin;
};

/// A started charger with a declared battery, watched by a monitor.
// uses-cert: stamp GOLD 11CF-ECFA-B70D-C272
struct MonitorRig : FakeBoard {
    // uses-cert: stamp GOLD 972C-4DFB-7BF4-37D3
    MonitorRig()
    {
        (void)charger.configureSafeCharge(
            *power::ChargeLimit::make(power::kMaxCharge));
        fitment.value = power::BatteryFitted::Yes;
    }

    power::Bq25896 charger{bus};
    power::Max17048 gauge{gaugeBus};
    power::PowerAlert alert{pin};
    power_test::FakeBatteryFitment fitment;
    power::ChargeKeeper keeper{
        {charger, fitment,
         power::ChargeSafety::fromBoot(power::StartupReport{}),
         *power::ChargeLimit::make(power::kMaxCharge)}};
    power::GaugeKeeper gaugeKeeper{gauge};
    power::PowerMonitor monitor{charger, gaugeKeeper, alert, keeper};
};

}  // namespace

// uses-cert: stamp GOLD 528B-5B9C-6E7A-A28E
TEST(PowerMonitorReport, PublishesTheStatusWithTheDecisionOfTheRound)
{
    MonitorRig rig;
    power::PowerStatusCell cell;
    rig.monitor.observe({.status = &cell});
    ASSERT_TRUE(rig.monitor.poll(power_test::kStartMs).has_value());
    const auto report = cell.report();
    ASSERT_TRUE(report.has_value());
    EXPECT_EQ(report->charge.state, ChargeState::On);
    EXPECT_EQ(report->charge.reason, ChargeHoldReason::None);
    EXPECT_EQ(report->status.battery, power::BatteryFitted::Yes);
}

// uses-cert: stamp GOLD EB7D-B61A-2AA5-2831
TEST(PowerHealth, IsNullBeforeTheFirstRound)
{
    const power::PowerHealth health;
    EXPECT_EQ(health.name().text(), "power");
    EXPECT_FALSE(health.renderValue().has_value());
}

// uses-cert: stamp GOLD E1BC-3B1C-720A-8C46
TEST(PowerHealth, WritesNullForWhatWasNotRead)
{
    power::PowerHealth health;
    health.cell().onRound({}, {});
    EXPECT_EQ(textOf(health), power_test::kUnreadPowerText);
}

// uses-cert: stamp GOLD 42E0-583E-308B-B55C
TEST(PowerHealth, WritesTheChargeTheFaultsAndTheLevel)
{
    power::PowerHealth health;
    auto status = readStatus(power::FaultSet{power::kBatteryFaultBit},
                             power::VbusPresence::Absent);
    status.gauge = power::GaugePresence::Present;
    status.level = power_test::kShownLevel;
    health.cell().onRound(status, {.state = ChargeState::Off,
                                   .reason = ChargeHoldReason::Fault});
    EXPECT_EQ(textOf(health), power_test::kFaultedPowerText);
}

// uses-cert: stamp GOLD 40B1-BF19-0E3C-D239
TEST(PowerHealth, NamesAnUnidentifiedCharger)
{
    power::PowerHealth health;
    auto status = readStatus({}, power::VbusPresence::Present);
    status.gauge = power::GaugePresence::Absent;
    health.cell().onRound(
        status, {.reason = ChargeHoldReason::NotIdentified});
    EXPECT_EQ(textOf(health), power_test::kUnidentifiedPowerText);
}

// The state of the battery arrives after the round; the copy keeps it.
// uses-cert: stamp GOLD 1DF7-8631-18E0-70D2
TEST(PowerHealth, ShowsACriticalBatteryThatHoldsTheAnalog)
{
    power::PowerHealth health;
    health.cell().onBattery(power::BatteryState::Critical);
    health.cell().onRound({}, {});
    EXPECT_NE(textOf(health).find(power_test::kHeldBatteryText),
              std::string::npos);
    health.cell().onBattery(power::BatteryState::Low);
    EXPECT_NE(textOf(health).find(power_test::kLowBatteryText),
              std::string::npos);
}

// The preference is read at each render, so a change shows at once.
// uses-cert: stamp GOLD A5A6-A290-302A-E7A4
TEST(PowerHealth, ShowsTheBoundAutomaticPowerOn)
{
    power::PowerHealth health;
    api_test::FakeAutoStore store;
    health.bindPreference(store);
    health.cell().onRound({}, {});
    EXPECT_NE(textOf(health).find(power_test::kAutoOffText), std::string::npos);
    store.value = power::AutoPreference::On;
    EXPECT_NE(textOf(health).find(power_test::kAutoOnText), std::string::npos);
}

namespace {

/// A listening view that answers what the test sets, and the time it was
/// asked at.
// uses-cert: stamp GOLD 638A-25F5-6293-1C80
class FakeListeningView final : public power::IListeningView {
public:
    /// The view set by the test.
    // uses-cert: stamp GOLD 2754-F24A-46EE-7461
    [[nodiscard]] power::ListeningView view(
        core::Instant<core::ms> now) const override
    {
        asked.push_back(now);
        return scripted();
    }

    /// The view every read answers.
    power::ListeningView answer{power::ListeningState::Off, std::nullopt,
                                power::OffCause::None};
    /// Times of the reads, in order.
    mutable std::vector<core::Instant<core::ms>> asked;

private:
    /// The scripted view.
    // uses-cert: stamp GOLD 1DC6-9F3B-7F38-E209
    [[nodiscard]] power::ListeningView scripted() const { return answer; }
};

/// A clock that stays where the test puts it.
// uses-cert: stamp GOLD 3A1F-BC02-81A4-D336
class StillClock final : public core::IMonotonicClock {
public:
    /// The time the test set.
    // uses-cert: stamp GOLD 8CB6-739D-3178-0D3D
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return at;
    }

    /// Where the clock stands.
    core::Instant<core::ms> at{power_test::kIdleOffLeft};
};

}  // namespace

// The listening is read at each render, at the time of the clock.
// uses-cert: stamp GOLD 228D-B61C-1A2B-7F78
TEST(PowerHealth, ShowsTheBoundListening)
{
    power::PowerHealth health;
    FakeListeningView view;
    const StillClock clock;
    view.answer = {power::ListeningState::Idle, power_test::kIdleOffLeft,
                   power::OffCause::Person};
    health.bindListening(view, clock);
    health.cell().onRound({}, {});
    EXPECT_TRUE(textOf(health).ends_with(power_test::kIdleListeningText));
    ASSERT_FALSE(view.asked.empty());
    EXPECT_EQ(view.asked.back(), clock.at);
    view.answer = {power::ListeningState::Off, std::nullopt,
                   power::OffCause::BatteryCritical};
    EXPECT_TRUE(textOf(health).ends_with(power_test::kOffListeningText));
}
