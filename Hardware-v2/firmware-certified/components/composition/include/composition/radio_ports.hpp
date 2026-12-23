// uses-cert: stamp-file GOLD EBEE-DF69-51F5-F713
/// @file
/// The answers the radio asks of the rest of the board, while the parts that
/// own them are not composed.
#pragma once

#include "boot/analog_view.hpp"
#include "radio/analog_state.hpp"
#include "radio/radio_use.hpp"

namespace composition {

/// The analog state of the radio, read from the view of the gate: one rule
/// for the radio and the confirmation.
// uses-cert: stamp GOLD 9BB4-CC65-93E4-127F
class RadioAnalogState final : public radio::IAnalogState {
public:
    /// Reads the view, which must outlive this state.
    explicit RadioAnalogState(const boot::IAnalogView& view) noexcept;

    /// Whether the analog pins may be used now.
    [[nodiscard]] bool analogOn() const override;

    /// Which power-on of the gate is the current one.
    [[nodiscard]] core::PowerEpoch powerCycles() const override;

private:
    const boot::IAnalogView& view_;
};

/// The use of the radio until the source selector is composed: always
/// another source, so the following never retunes on its own. Listening
/// would let it act while the user hears Bluetooth.
// uses-cert: stamp GOLD 5887-AAEF-47FA-562D
class RadioUseBeforeSelector final : public radio::IRadioUse {
public:
    /// Always OtherSource.
    [[nodiscard]] radio::RadioUse use() const override;
};

}  // namespace composition
