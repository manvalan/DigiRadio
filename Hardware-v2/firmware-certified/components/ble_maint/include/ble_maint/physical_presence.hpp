// uses-cert: stamp-file GOLD F4A9-81FB-0789-3559
/// @file
/// Physical presence: proof that someone is at the board.
#pragma once

#include <cstdint>

#include "boot/reset_history.hpp"
#include "core/point.hpp"

namespace ble_maint {

/// Someone is taken to be at the board only during the first
/// kRecoveryWindow after a boot that followed a power-on: the power was
/// taken away and given back. No network request and no software restart can
/// cause that kind of reset.
// uses-cert: stamp GOLD 7020-8589-5D69-19BE
class PhysicalPresence {
public:
    /// Reads the reset kind from the history, which must outlive this.
    explicit PhysicalPresence(const boot::IResetHistory& resets) noexcept;

    /// True when this boot began with a power-on and now is still inside
    /// the window.
    [[nodiscard]] bool isPresent(core::Instant<core::ms> now) const noexcept;

private:
    const boot::IResetHistory& resets_;
};

}  // namespace ble_maint
