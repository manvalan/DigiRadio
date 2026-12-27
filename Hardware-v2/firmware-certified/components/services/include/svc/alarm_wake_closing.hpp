// uses-cert: stamp-file GOLD 524C-B657-2CB4-D07B
/// @file
/// The closing of an alarm: standby, chosen volume, supply.
#pragma once

#include "core/point.hpp"
#include "svc/alarm_wake_ports.hpp"
#include "svc/source_control.hpp"
#include "svc/volume_port.hpp"

namespace svc {

/// What is left to do to close.
// uses-cert: stamp GOLD 2F20-AE53-AF15-1D6B
struct ClosingPlan {
    /// Take the standby.
    bool standby{false};
    /// Set the chosen volume back.
    bool volume{false};
    /// Give back the power-on of the alarm.
    bool supply{false};
};

/// What the closing acts through. All of it outlives the closing.
// uses-cert: stamp GOLD 75E2-CB9F-A939-4A9D
struct WakeClosingPorts {
    IStandby& standby;
    IVolume& volume;
    const IChosenVolume& chosen;
    IWakeSupply& supply;
};

/// Carries out a plan, one call for each round. The chosen volume is set
/// back also when the standby is refused, or the radio would stay audible at
/// the volume of the alarm. After kAlarmWakeBudget a step that fails is
/// dropped, the supply being tried in any case.
// uses-cert: stamp GOLD C9DD-6F7D-156A-753B
class WakeClosing final {
public:
    /// The ports must outlive this.
    // uses-cert: stamp GOLD A2E8-CD3A-6C3B-C98D
    explicit WakeClosing(const WakeClosingPorts& ports) noexcept
        : ports_(ports) {}

    /// Takes a new plan.
    void start(const ClosingPlan& plan, core::Instant<core::ms> now) noexcept;

    /// The next call of the plan.
    void advance(core::Instant<core::ms> now);

    /// Whether nothing is left.
    [[nodiscard]] bool done() const noexcept;

private:
    void enterStandby();
    void restore(core::Instant<core::ms> now);
    void release(core::Instant<core::ms> now);
    [[nodiscard]] bool expired(core::Instant<core::ms> now) const noexcept;

    WakeClosingPorts ports_;
    ClosingPlan left_{};
    core::Instant<core::ms> started_{core::Delay<core::ms>{0}};
};

}  // namespace svc
