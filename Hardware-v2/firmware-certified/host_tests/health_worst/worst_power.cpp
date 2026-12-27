// uses-cert: stamp-file GOLD A0F8-BFA2-0F48-F279
/// @file
/// Worst case of "power": the real section over the longest report, with
/// the preference and the listening bound.

#include <cstdint>
#include <expected>
#include <limits>
#include <optional>

#include "core/monotonic_clock.hpp"
#include "power/charge_level_constants.hpp"
#include "power/full_charge.hpp"
#include "power/gauge_constants.hpp"
#include "power/i_analog_preference.hpp"
#include "power/listening_types.hpp"
#include "power/power_health.hpp"
#include "power/power_health_constants.hpp"
#include "worst_cases.hpp"

namespace health_worst {

namespace {

using Millivolts = std::numeric_limits<core::Voltage<core::mV>::Rep>;
using Milliseconds = std::numeric_limits<core::Delay<core::ms>::Rep>;

/// The stored preference: off, the longer word.
// uses-cert: stamp GOLD 03D1-4175-DEA1-4B75
class OffPreference final : public power::IAnalogPreference {
public:
    /// Off.
    // uses-cert: stamp GOLD C09F-28BF-A97E-E811
    [[nodiscard]] power::AutoPreference current() const override
    {
        return power::AutoPreference::Off;
    }

    /// Refuses: the worst case only reads.
    // uses-cert: stamp GOLD 1364-6A21-458D-D661
    [[nodiscard]] platform::PlatformStatus set(
        const platform::ExplicitCommand&, power::AutoPreference) override
    {
        return std::unexpected(platform::PlatformError::Denied);
    }
};

/// The longest listening: its longest state, the longest wait before the
/// idle switch-off and the longest cause.
// uses-cert: stamp GOLD DE90-39CC-7F28-6BA5
class LongestListening final : public power::IListeningView {
public:
    /// The same view at any time.
    // uses-cert: stamp GOLD 0D2D-81C9-5827-4B09
    [[nodiscard]] power::ListeningView view(
        core::Instant<core::ms>) const override
    {
        return {longestOf<power::ListeningState>(power::kListeningWords),
                core::Delay<core::ms>{Milliseconds::max()},
                power::OffCause::BatteryCritical};
    }
};

/// A clock at its origin.
// uses-cert: stamp GOLD 7C19-F9A5-E2B2-99CF
class OriginClock final : public core::IMonotonicClock {
public:
    /// The origin.
    // uses-cert: stamp GOLD C785-4A61-201B-B3B2
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{0}};
    }
};

/// A charger read without input, with a fitted battery and a gauge read
/// at the highest values.
// uses-cert: stamp GOLD F394-68F3-66A5-69B8
power::PowerStatus longestStatus()
{
    power::PowerStatus status;
    status.battery = power::BatteryFitted::Yes;
    status.reading = power::ChargerReading{
        {power::ChargePhase::NotCharging, power::InputPower::NotGood, {}},
        power::VbusPresence::Absent};
    status.gauge = power::GaugePresence::Present;
    status.level = power::BatteryLevel{
        core::Voltage<core::mV>{Millivolts::max()},
        power::StateOfCharge{
            std::numeric_limits<power::StateOfCharge::Rep>::max()}};
    return status;
}

/// A charge in an unknown state, held for the longest reason, reapplied
/// the most times, with the highest limit read back.
// uses-cert: stamp GOLD 4EDE-643D-9B39-1509
power::ChargeDecision longestCharge()
{
    power::ChargeDecision charge;
    charge.reason = power::ChargeHoldReason::UnsafeSession;
    charge.reapplied =
        power::ReapplyCount{std::numeric_limits<std::uint32_t>::max()};
    charge.chargeLimit = core::Voltage<core::mV>{Millivolts::max()};
    return charge;
}

/// The highest full charge the mark keeps.
// uses-cert: stamp GOLD 3A39-B621-9F1F-7F33
std::optional<power::FullCharge> highestFull()
{
    return power::FullCharge::make(power::StateOfCharge{
        static_cast<power::StateOfCharge::Rep>(
            power::kFullMarkHighest.value() * power::kSocStepsPerPercent)});
}

}  // namespace

// uses-cert: stamp GOLD 501E-FEA7-64D0-EE9B
WorstCase worstPower()
{
    power::PowerHealth health;
    const OffPreference preference;
    const LongestListening listening;
    const OriginClock clock;
    health.bindPreference(preference);
    health.bindListening(listening, clock);
    health.cell().onRound(longestStatus(), longestCharge());
    health.cell().onBattery(power::BatteryState::Critical);
    health.cell().onFullCharge(highestFull());
    return {health.name().text(), textOf(health.renderValue())};
}

}  // namespace health_worst
