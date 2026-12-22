// uses-cert: stamp-file GOLD 38FF-F5DC-0C7E-62A6
/// @file
/// The power-on of the analog section that the radio is working in.
#pragma once

#include <cstdint>

#include "radio/analog_state.hpp"

namespace radio {

/// Remembers one power-on of the analog section and says whether the chip
/// lines and bus may still be driven in it: the section is on and was not
/// powered again since. Only the radio task uses it.
// uses-cert: stamp GOLD 448E-203A-F646-1511
class AnalogWindow {
public:
    /// Opens on the power-on of now; the state must outlive the window.
    explicit AnalogWindow(const IAnalogState& analog);

    /// Moves to the power-on of now: call it once the chip is forgotten.
    void open();

    /// True while the section is on.
    [[nodiscard]] bool isOn() const;

    /// True when the section was not powered again since open().
    [[nodiscard]] bool isCurrent() const;

    /// True while the section is on and current.
    [[nodiscard]] bool isUsable() const;

private:
    const IAnalogState& analog_;
    std::uint32_t opened_;
};

}  // namespace radio
