// uses-cert: stamp-file GOLD CA10-27C1-F582-4EAD
/// @file
/// The conditions to start and to go on with a U14 operation.
#pragma once

#include <expected>

#include "boot/wifi_roaming.hpp"
#include "dsp/analog_power.hpp"
#include "dsp/u14_ports.hpp"
#include "dsp/u14_types.hpp"

namespace dsp {

/// Asked before the operation and again before each step. It only asks.
// uses-cert: stamp GOLD E882-C34A-6ED3-96F3
class U14Gate {
public:
    /// Uses the sources, which must outlive the gate.
    // uses-cert: stamp GOLD AD71-2C75-AFD3-6A3B
    U14Gate(const IAnalogPower& analog, const boot::IOtaState& ota,
        const IBridgeActivity& bridge) noexcept
        : analog_(analog), ota_(ota), bridge_(bridge) {}

    /// The first reason against, if any: analog supply off, an update being
    /// received, the bridge open.
    [[nodiscard]] std::expected<void, U14Refusal> check() const;

private:
    const IAnalogPower& analog_;
    const boot::IOtaState& ota_;
    const IBridgeActivity& bridge_;
};

}  // namespace dsp
