// uses-cert: stamp-file GOLD 4775-12D5-46FA-75FC
/// @file
/// Mute and analog off before a restart.

#include "composition/late_restart_quiet.hpp"

namespace composition {

// uses-cert: stamp GOLD D57B-F220-4328-2EFD
LateRestartQuiet::LateRestartQuiet(platform::AnalogGate& gate) noexcept
    : gate_(gate)
{
}

// uses-cert: stamp GOLD D57C-93DE-1A41-56A3
void LateRestartQuiet::attach(svc::IMute& mute) noexcept
{
    mute_ = &mute;
}

// uses-cert: stamp GOLD 19EB-A4CC-680D-6C74
void LateRestartQuiet::mute()
{
    if (mute_ != nullptr) {
        static_cast<void>(mute_->mute());
    }
}

/// The gate floats the analog pins and cuts the power even after a failure.
// uses-cert: stamp GOLD 812E-7E18-347E-72A0
void LateRestartQuiet::analogOff()
{
    static_cast<void>(gate_.shutDown());
}

}  // namespace composition
