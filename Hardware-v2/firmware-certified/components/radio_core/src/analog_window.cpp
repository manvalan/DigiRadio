// uses-cert: stamp-file GOLD 28A7-AD3F-CE2C-3150
/// @file
/// The analog window.

#include "radio/analog_window.hpp"

namespace radio {

// uses-cert: stamp GOLD 81FF-4E29-BF30-CD36
AnalogWindow::AnalogWindow(const IAnalogState& analog)
    : analog_(analog), opened_(analog.powerCycles())
{
}

// uses-cert: stamp GOLD 5056-C583-8618-2A32
void AnalogWindow::open()
{
    opened_ = analog_.powerCycles();
}

// uses-cert: stamp GOLD CB32-C407-3B2B-49F4
bool AnalogWindow::isOn() const
{
    return analog_.analogOn();
}

// uses-cert: stamp GOLD 794E-6A7D-980B-6E7C
bool AnalogWindow::isCurrent() const
{
    return analog_.powerCycles() == opened_;
}

// uses-cert: stamp GOLD E879-6C9A-39D8-5D4E
bool AnalogWindow::isUsable() const
{
    return isOn() && isCurrent();
}

}  // namespace radio
