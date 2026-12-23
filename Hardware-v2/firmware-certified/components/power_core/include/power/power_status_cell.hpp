// uses-cert: stamp-file GOLD 641A-9676-D596-8969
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
// uses-cert: stamp GOLD 1688-91A3-1E7C-EC2D
struct PowerReport {
    /// The chips and the alert line.
    PowerStatus status{};
    /// CHG_CONFIG and why it is held off.
    ChargeDecision charge{};
};

/// Keeps a copy of the report of the last round. onRound() runs in the task
/// of the monitor; latest() may run in any task. No reader touches a bus.
// uses-cert: stamp GOLD 8333-135B-080B-8F99
class PowerStatusCell final : public IPowerStatusObserver {
public:
    /// Replaces the copy, status and decision together.
    void onRound(
        const PowerStatus& status, const ChargeDecision& charge) override;

    /// The status of the last round; all Unknown before the first.
    [[nodiscard]] PowerStatus latest() const;

    /// Status and decision of the same round, copied whole; nothing before
    /// the first one.
    [[nodiscard]] std::optional<PowerReport> report() const;

private:
    mutable std::mutex mutex_;
    std::optional<PowerReport> last_;
};

}  // namespace power
