// uses-cert: stamp-file GOLD 9CBC-AE52-932D-883B
/// @file
/// The answers the radio asks of the rest of the board.
#include "composition/radio_ports.hpp"

namespace composition {

// uses-cert: stamp GOLD CD59-F149-4834-465A
RadioAnalogState::RadioAnalogState(const boot::IAnalogView& view) noexcept
    : view_{view}
{
}

// uses-cert: stamp GOLD 9605-1D1C-B7EF-E239
bool RadioAnalogState::analogOn() const
{
    return view_.analogOn();
}

// uses-cert: stamp GOLD C38F-A1E5-9B4B-DD80
core::PowerEpoch RadioAnalogState::powerCycles() const
{
    return view_.powerEpoch();
}

// uses-cert: stamp GOLD 197C-57F4-13E2-4E10
radio::RadioUse RadioUseBeforeSelector::use() const
{
    return radio::RadioUse::OtherSource;
}

}  // namespace composition
