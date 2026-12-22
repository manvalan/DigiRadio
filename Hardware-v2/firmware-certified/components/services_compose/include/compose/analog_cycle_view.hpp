// uses-cert: stamp-file GOLD 19D3-BC8C-918F-7543
/// @file
/// The analog supply as the restore sees it, from the selector's port.
#pragma once

#include <cstdint>

#include "svc/analog_cycle.hpp"
#include "svc/source_ports.hpp"

namespace compose {

/// Lets one adapter of the analog supply serve selector and restore.
// uses-cert: stamp GOLD CE61-0140-1646-92EA
class AnalogCycleView final : public svc::IAnalogCycle {
public:
    /// The status must outlive the view.
    explicit AnalogCycleView(const svc::IAnalogStatus& status) noexcept;

    /// True while the analog supply is on.
    [[nodiscard]] bool analogOn() const override;

    /// How many times the supply was switched on.
    [[nodiscard]] std::uint32_t powerCycles() const override;

private:
    const svc::IAnalogStatus& status_;
};

}  // namespace compose
