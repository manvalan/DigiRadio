// uses-cert: stamp-file GOLD FA85-3D5D-095F-79E9
/// @file
/// The beating pause.

#include "radio/beating_delay.hpp"

namespace radio {

// uses-cert: stamp GOLD E09E-5DC6-006C-D388
BeatingDelay::BeatingDelay(IDelay& inner, IAlive& alive) noexcept
    : inner_(inner), alive_(alive)
{
}

// uses-cert: stamp GOLD 29A5-8221-2C29-B23B
void BeatingDelay::wait(core::Delay<core::ms> duration)
{
    inner_.wait(duration);
    alive_.beat();
}

}  // namespace radio
