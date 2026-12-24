// uses-cert: stamp-file GOLD E76B-387C-78D6-B9E5
/// @file
/// The last power status, shared between the task that polls the chips and
/// the tasks that report it.
#pragma once

#include <mutex>
#include <optional>

#include "power/power_observers.hpp"
#include "power/power_status.hpp"

namespace power {

/// The status of one round and the charge decision taken in it.
// uses-cert: stamp GOLD 0E24-6EC1-C556-DF3F
struct PowerReport {
    /// The chips and the alert line.
    PowerStatus status{};
    /// CHG_CONFIG and why it is held off.
    ChargeDecision charge{};
    /// The low battery; Critical holds the analog domain off.
    BatteryState battery{BatteryState::Unknown};
};

/// Keeps a copy of the report of the last round. onRound() and onBattery()
/// run in the power task; latest() may run in any task. No reader touches a
/// bus.
// uses-cert: stamp GOLD 0B3F-40C8-20A3-9AC4
class PowerStatusCell final : public IPowerStatusObserver,
                              public IBatteryObserver {
public:
    /// Replaces the copy, status and decision together.
    void onRound(
        const PowerStatus& status, const ChargeDecision& charge) override;

    /// Replaces the state of the battery.
    void onBattery(BatteryState state) override;

    /// The status of the last round; all Unknown before the first.
    [[nodiscard]] PowerStatus latest() const;

    /// Status, decision and battery state, copied whole under one lock;
    /// nothing before the first round.
    [[nodiscard]] std::optional<PowerReport> report() const;

private:
    mutable std::mutex mutex_;
    std::optional<PowerReport> last_;
    BatteryState battery_{BatteryState::Unknown};
};

}  // namespace power
