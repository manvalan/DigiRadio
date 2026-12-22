// uses-cert: stamp-file GOLD 2A68-3062-7BF2-8D92
/// @file
/// Keeps the UART lines of the BT1058 in step with the analog supply.

#include "bt1058/bt_serial_hookup.hpp"

#include <cstdint>

namespace bt1058 {

// uses-cert: stamp GOLD 7240-F02A-0A0D-7C59
BtSerialHookup::BtSerialHookup(platform::IUartLines& lines) noexcept
    : lines_(lines)
{
}

// uses-cert: stamp GOLD CDCA-9083-F3B5-1B16
void BtSerialHookup::follow(AnalogState analog)
{
    if (analog == AnalogState::On) {
        if (state_ != Hookup::Connected) {
            record(lines_.connect(), Hookup::Connected);
        }
    } else if (state_ != Hookup::Released) {
        record(lines_.release(), Hookup::Released);
    }
}

// uses-cert: stamp GOLD 9871-AC05-1D45-3CFF
bool BtSerialHookup::isConnected() const noexcept
{
    return state_ == Hookup::Connected;
}

// uses-cert: stamp GOLD 42AF-1153-11E1-3D8A
std::uint32_t BtSerialHookup::failures() const noexcept
{
    return failures_;
}

// uses-cert: stamp GOLD E6E2-F9D4-F3B9-235B
void BtSerialHookup::record(const platform::PlatformStatus& outcome,
                            Hookup reached)
{
    state_ = outcome ? reached : Hookup::Uncertain;
    failures_ += outcome ? 0 : 1;
}

}  // namespace bt1058
