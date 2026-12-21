// uses-cert: stamp-file GOLD 353D-B172-6DD4-92E9
/// @file
/// The analog supply of the BT1058 as the analog gate of the board tells it.
#pragma once

#include <cstdint>

#include "bt1058/bt_analog_view.hpp"
#include "platform/analog_gate.hpp"

namespace bt1058 {

/// Looks at the gate and nothing else: it cannot switch the supply and
/// touches no pin.
// uses-cert: stamp GOLD 1D2F-8DB1-E33F-382B
class GateAnalogView final : public IBtAnalogView {
public:
    /// Looks at the gate, which must outlive it.
    explicit GateAnalogView(const platform::AnalogGate& gate) noexcept;

    /// On only when the gate says the analog pins may be used, that is with
    /// the supply on and settled; Off otherwise.
    [[nodiscard]] AnalogState analog(std::uint32_t nowMs) const override;

private:
    const platform::AnalogGate& gate_;
};

}  // namespace bt1058
