// uses-cert: stamp-file GOLD 4C81-5127-9CF6-4FE6
/// @file
/// One reason of the gate, as a service holds it.

#include "dsp_ports/sound_hold_adapter.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD A9E6-C68F-7C48-5A43
void SoundHoldAdapter::hold() noexcept
{
    gate_.hold(reason_);
}

// uses-cert: stamp GOLD C4C6-7BD7-1124-8401
void SoundHoldAdapter::release() noexcept
{
    gate_.release(reason_);
}

}  // namespace dsp_ports
