// uses-cert: stamp-file GOLD 9110-C09A-3CA8-F710
/// @file
/// The analog supply as the restore sees it, from the selector's port.
#pragma once

#include "svc/analog_cycle.hpp"
#include "svc/source_ports.hpp"

namespace compose {

/// Lets one adapter of the analog supply serve selector and restore.
// uses-cert: stamp GOLD 228A-BC75-2B3A-485D
class AnalogCycleView final : public svc::IAnalogCycle {
public:
    /// The status must outlive the view.
    explicit AnalogCycleView(const svc::IAnalogStatus& status) noexcept;

    /// True while the analog supply is on.
    [[nodiscard]] bool analogOn() const override;

    /// Which power-on of the supply is the current one.
    [[nodiscard]] core::PowerEpoch powerEpoch() const override;

private:
    const svc::IAnalogStatus& status_;
};

}  // namespace compose
