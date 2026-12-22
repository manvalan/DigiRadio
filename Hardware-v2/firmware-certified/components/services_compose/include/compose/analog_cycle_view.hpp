// uses-cert: stamp-file GOLD EC72-782A-3220-1A17
/// @file
/// The analog supply as the restore sees it, from the selector's port.
#pragma once

#include "core/power_epoch.hpp"
#include "svc/analog_cycle.hpp"
#include "svc/source_ports.hpp"

namespace compose {

/// Lets one adapter of the analog supply serve selector and restore.
// uses-cert: stamp GOLD 0177-4071-52FF-887A
class AnalogCycleView final : public svc::IAnalogCycle {
public:
    /// The status must outlive the view.
    explicit AnalogCycleView(const svc::IAnalogStatus& status) noexcept;

    /// True while the analog supply is on.
    [[nodiscard]] bool analogOn() const override;

    /// The epoch of the supply, as the status tells it.
    [[nodiscard]] core::PowerEpoch powerCycles() const override;

private:
    const svc::IAnalogStatus& status_;
};

}  // namespace compose
