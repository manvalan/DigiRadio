// uses-cert: stamp-file GOLD 27A7-5DE1-7815-E0DF
/// @file
/// The analog window.

#include "radio/analog_window.hpp"

namespace radio {

// uses-cert: stamp GOLD BECC-FFC1-155C-409B
AnalogWindow::AnalogWindow(const IAnalogState& analog)
    : analog_(analog), opened_(analog.powerCycles())
{
}

// uses-cert: stamp GOLD 2E66-037F-7D5F-78BB
void AnalogWindow::open()
{
    opened_ = analog_.powerCycles();
}

// uses-cert: stamp GOLD 5217-A75E-97B8-ECBB
bool AnalogWindow::isOn() const
{
    return analog_.analogOn();
}

// uses-cert: stamp GOLD D818-C6D4-14BE-D858
bool AnalogWindow::isCurrent() const
{
    return analog_.powerCycles() == opened_;
}

// uses-cert: stamp GOLD 0B41-30A7-BAE6-AEE2
bool AnalogWindow::isUsable() const
{
    return isOn() && isCurrent();
}

}  // namespace radio
