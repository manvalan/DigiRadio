// uses-cert: stamp-file GOLD DDDA-DED0-09D5-8C06
/// @file
/// The analog supply of the BT1058 as the analog gate of the board tells it.
#pragma once

#include <cstdint>

#include "bt1058/bt_analog_view.hpp"
#include "core/point.hpp"
#include "platform/analog_gate.hpp"

namespace bt1058 {

/// Looks at the gate and nothing else: it cannot switch the supply and
/// touches no pin.
// uses-cert: stamp GOLD 7BFD-62DC-9A09-41F7
class GateAnalogView final : public IBtAnalogView {
public:
    /// Looks at the gate, which must outlive it.
    explicit GateAnalogView(const platform::AnalogGate& gate) noexcept;

    /// On only when the gate says the analog pins may be used, that is with
    /// the supply on and settled; Off otherwise.
    [[nodiscard]] AnalogState analog(
        core::Instant<core::ms> now) const override;

    /// The power-ups the gate has counted.
    [[nodiscard]] core::PowerEpoch powerEpoch() const override;

private:
    const platform::AnalogGate& gate_;
};

}  // namespace bt1058
