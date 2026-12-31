// uses-cert: stamp-file GOLD 481E-00E1-87D0-6410
/// @file
/// The download gate over the busy flash.
#include "usb/busy_flash_gate.hpp"

namespace usb {

// uses-cert: stamp GOLD 12DD-C3BE-9D84-0CCC
BusyFlashGate::BusyFlashGate(const boot::IOtaState& busy) noexcept
    : busy_(busy)
{
}

// uses-cert: stamp GOLD 653C-AE95-C6A6-4301
bool BusyFlashGate::mayEnter() const
{
    return !busy_.inProgress();
}

}  // namespace usb
