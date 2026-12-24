// uses-cert: stamp-file GOLD C5BB-47D7-4533-ACCF
/// @file
/// Mute and analog off before a restart.

#include "composition/late_restart_quiet.hpp"

namespace composition {

// uses-cert: stamp GOLD 8E3F-36A2-288E-3F4E
LateRestartQuiet::LateRestartQuiet(platform::AnalogGate& gate) noexcept
    : gate_(gate)
{
}

// uses-cert: stamp GOLD B0D5-D0BD-8652-402D
void LateRestartQuiet::attach(svc::IMute& mute) noexcept
{
    mute_ = &mute;
}

// uses-cert: stamp GOLD 80D8-4FDD-61AB-21F0
void LateRestartQuiet::mute()
{
    if (mute_ != nullptr) {
        static_cast<void>(mute_->mute());
    }
}

/// The gate floats the analog pins and cuts the power even after a failure.
// uses-cert: stamp GOLD 4C72-0448-625C-DB1D
void LateRestartQuiet::analogOff()
{
    static_cast<void>(gate_.shutDown());
}

}  // namespace composition
