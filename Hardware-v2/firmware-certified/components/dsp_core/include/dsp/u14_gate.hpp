// uses-cert: stamp-file GOLD 5D9A-E4BF-937A-EC96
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
// uses-cert: stamp GOLD 0910-0DC2-3D67-CE52
class U14Gate {
public:
    /// Uses the sources, which must outlive the gate.
    // uses-cert: stamp GOLD 2DDD-AF17-260D-4F68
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
