// uses-cert: stamp-file GOLD 27A7-5DE1-7815-E0DF
/// @file
/// The analog window.

#include "radio/analog_window.hpp"

namespace radio {

// uses-cert: stamp GOLD 1F93-7028-C7C0-0C8D
AnalogWindow::AnalogWindow(const IAnalogState& analog)
    : analog_(analog), opened_(analog.powerCycles())
{
}

// uses-cert: stamp GOLD 2EF9-DBD0-2578-5A3A
void AnalogWindow::open()
{
    opened_ = analog_.powerCycles();
}

// uses-cert: stamp GOLD FF8B-F142-603C-F44D
bool AnalogWindow::isOn() const
{
    return analog_.analogOn();
}

// uses-cert: stamp GOLD 9AD0-2744-27BA-00C7
bool AnalogWindow::isCurrent() const
{
    return analog_.powerCycles() == opened_;
}

// uses-cert: stamp GOLD 886A-6AC5-4671-0848
bool AnalogWindow::isUsable() const
{
    return isOn() && isCurrent();
}

}  // namespace radio
