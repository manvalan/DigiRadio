// uses-cert: stamp-file GOLD A1D8-2725-C2C3-B8D0
/// @file
/// The beating pause.

#include "radio/beating_delay.hpp"

namespace radio {

// uses-cert: stamp GOLD 837F-A245-080F-AD73
BeatingDelay::BeatingDelay(IDelay& inner, IAlive& alive) noexcept
    : inner_(inner), alive_(alive)
{
}

// uses-cert: stamp GOLD 54D7-8356-A546-6089
void BeatingDelay::waitMs(std::uint32_t ms)
{
    inner_.waitMs(ms);
    alive_.beat();
}

}  // namespace radio
