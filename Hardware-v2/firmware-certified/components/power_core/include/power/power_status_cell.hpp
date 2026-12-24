// uses-cert: stamp-file GOLD FC2B-0756-8B81-F50F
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
// uses-cert: stamp GOLD A9BC-E80F-B81C-9BD0
struct PowerReport {
    /// The chips and the alert line.
    PowerStatus status{};
    /// CHG_CONFIG and why it is held off.
    ChargeDecision charge{};
    /// The low battery; Critical holds the analog domain off.
    BatteryState battery{BatteryState::Unknown};
    /// The recorded full charge; nothing while none is.
    std::optional<FullCharge> full{};
};

/// Keeps a copy of the report of the last round. onRound(), onBattery() and
/// onFullCharge() run in the power task; latest() may run in any task. No
/// reader touches a bus.
// uses-cert: stamp GOLD 108A-836D-CCEF-4B57
class PowerStatusCell final : public IPowerStatusObserver,
                              public IBatteryObserver,
                              public IFullChargeObserver {
public:
    /// Replaces the copy, status and decision together.
    void onRound(
        const PowerStatus& status, const ChargeDecision& charge) override;

    /// Replaces the state of the battery.
    void onBattery(BatteryState state) override;

    /// Replaces the recorded full charge.
    void onFullCharge(const std::optional<FullCharge>& full) override;

    /// The status of the last round; all Unknown before the first.
    [[nodiscard]] PowerStatus latest() const;

    /// Status, decision and battery state, copied whole under one lock;
    /// nothing before the first round.
    [[nodiscard]] std::optional<PowerReport> report() const;

private:
    mutable std::mutex mutex_;
    std::optional<PowerReport> last_;
    BatteryState battery_{BatteryState::Unknown};
    std::optional<FullCharge> full_{};
};

}  // namespace power
