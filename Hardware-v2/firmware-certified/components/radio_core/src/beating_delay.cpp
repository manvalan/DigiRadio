// uses-cert: stamp-file GOLD 1ECC-B83B-7917-D009
/// @file
/// The beating pause.

#include "radio/beating_delay.hpp"

namespace radio {

// uses-cert: stamp GOLD 5DCB-F98F-9976-7A38
BeatingDelay::BeatingDelay(IDelay& inner, IAlive& alive) noexcept
    : inner_(inner), alive_(alive)
{
}

// uses-cert: stamp GOLD 0D28-F2DF-939F-26BF
void BeatingDelay::wait(core::Delay<core::ms> duration)
{
    inner_.wait(duration);
    alive_.beat();
}

}  // namespace radio
