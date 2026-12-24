// uses-cert: stamp-file GOLD 9D2D-1E08-087A-EC15
/// @file
/// Keeps the UART lines of the BT1058 in step with the analog supply.

#include "bt1058/bt_serial_hookup.hpp"

#include <cstdint>

namespace bt1058 {

// uses-cert: stamp GOLD B49D-3E18-F310-A927
BtSerialHookup::BtSerialHookup(platform::IUartLines& lines) noexcept
    : lines_(lines)
{
}

// uses-cert: stamp GOLD EA9B-AAF4-D08A-8E33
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

// uses-cert: stamp GOLD 950F-CB7D-AFAB-678C
bool BtSerialHookup::isConnected() const noexcept
{
    return state_ == Hookup::Connected;
}

// uses-cert: stamp GOLD 5C19-34AB-C4D5-DC78
std::uint32_t BtSerialHookup::failures() const noexcept
{
    return failures_;
}

// uses-cert: stamp GOLD E115-C45C-7879-FEF9
void BtSerialHookup::record(const platform::PlatformStatus& outcome,
                            Hookup reached)
{
    state_ = outcome ? reached : Hookup::Uncertain;
    failures_ += outcome ? 0 : 1;
}

}  // namespace bt1058
