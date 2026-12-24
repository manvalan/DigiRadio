// uses-cert: stamp-file GOLD 285D-6A83-5987-9A7A
/// @file
/// The answers the radio asks of the rest of the board.
#include "composition/radio_ports.hpp"

namespace composition {

// uses-cert: stamp GOLD 0242-5316-0693-02C4
RadioAnalogState::RadioAnalogState(const boot::IAnalogView& view) noexcept
    : view_{view}
{
}

// uses-cert: stamp GOLD DB5B-A23F-8A1D-C0B3
bool RadioAnalogState::analogOn() const
{
    return view_.analogOn();
}

// uses-cert: stamp GOLD F52C-9313-8020-7B96
core::PowerEpoch RadioAnalogState::powerCycles() const
{
    return view_.powerEpoch();
}

// uses-cert: stamp GOLD 6F8F-00C9-8A02-9CDB
radio::RadioUse RadioUseBeforeSelector::use() const
{
    return radio::RadioUse::OtherSource;
}

}  // namespace composition
