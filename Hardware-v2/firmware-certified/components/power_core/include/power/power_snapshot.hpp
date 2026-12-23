// uses-cert: stamp-file GOLD 2239-F4BB-1D4C-572B
/// @file
/// The whole power state as one value, handed from the services task to the
/// tasks that only read it.
#pragma once

#include <mutex>
#include <optional>

#include "power/charge_decision.hpp"
#include "power/power_monitor.hpp"

namespace power {

/// What the services task knew at the end of one tick.
// uses-cert: stamp GOLD 38D6-7AB0-50AC-C480
struct PowerSnapshot {
    /// The chips and the alert line, as the monitor left them.
    PowerStatus status{};
    /// What the keeper decided about the charge.
    ChargeDecision charge{};
};

/// Where the other tasks read the power state: the health card and the
/// routes of the app. Safe to call from any task.
// uses-cert: stamp GOLD 6A96-76AA-1AF9-8C0B
class IPowerSnapshotSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IPowerSnapshotSource() = default;

    /// A copy of the latest snapshot, whole; nothing before the first one.
    [[nodiscard]] virtual std::optional<PowerSnapshot> snapshot() const = 0;
};

/// Holds the latest snapshot. It is written and copied whole under one
/// lock, so a reader never sees fields of two ticks.
// uses-cert: stamp GOLD 1238-8F5F-EBE8-F76E
class PowerSnapshotCell final : public IPowerSnapshotSource {
public:
    /// Replaces the snapshot.
    void publish(const PowerSnapshot& next);

    /// A copy of the latest snapshot.
    [[nodiscard]] std::optional<PowerSnapshot> snapshot() const override;

private:
    mutable std::mutex mutex_;
    std::optional<PowerSnapshot> latest_;
};

}  // namespace power
