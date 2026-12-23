// uses-cert: stamp-file GOLD DCDD-97FA-3AA5-B21F
/// @file
/// Mute and analog off before a restart, over parts the start attaches late.
#pragma once

#include "boot/reject_restart.hpp"
#include "platform/analog_gate.hpp"
#include "svc/source_ports.hpp"

namespace composition {

/// Quiets the board through the gate and, once attached, through the mute of
/// the services, which is built after the confirmation.
// uses-cert: stamp GOLD DB46-A750-952E-5050
class LateRestartQuiet final : public boot::IRestartQuiet {
public:
    /// The gate must outlive this.
    explicit LateRestartQuiet(platform::AnalogGate& gate) noexcept;

    /// Sends every later mute to it; it must outlive this.
    void attach(svc::IMute& mute) noexcept;

    /// The attached mute, best effort; nothing without one.
    void mute() override;

    /// Shuts the analog domain down, best effort.
    void analogOff() override;

private:
    platform::AnalogGate& gate_;
    svc::IMute* mute_ = nullptr;
};

}  // namespace composition
