// uses-cert: stamp-file GOLD A0ED-1C03-5AFC-0408
/// @file
/// Physical presence: proof that someone is at the board.
#pragma once

#include <cstdint>

#include "boot/reset_history.hpp"

namespace ble_maint {

/// Someone is taken to be at the board only during the first
/// kRecoveryWindowMs after a boot that followed a power-on: the power was
/// taken away and given back. No network request and no software restart can
/// cause that kind of reset.
// uses-cert: stamp GOLD 8D0E-9328-876A-7410
class PhysicalPresence {
public:
    /// Reads the reset kind from the history, which must outlive this.
    explicit PhysicalPresence(const boot::IResetHistory& resets) noexcept;

    /// True when this boot began with a power-on and nowMs is still inside
    /// the window.
    [[nodiscard]] bool isPresent(std::uint64_t nowMs) const noexcept;

private:
    const boot::IResetHistory& resets_;
};

}  // namespace ble_maint
