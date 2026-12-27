// uses-cert: stamp-file GOLD 7E2F-5EB9-FBAF-7C30
/// @file
/// The values of a POWER_UP trial over the factory ones.

#include "radio/power_up_trial.hpp"

namespace radio {

// uses-cert: stamp GOLD A3DC-DE06-AE96-0E0C
bool PowerUpTrial::empty() const noexcept
{
    return *this == PowerUpTrial{};
}

// uses-cert: stamp GOLD 4FE1-4AC5-7D72-C6F1
PowerUpParams PowerUpTrial::over(const PowerUpParams& factory) const noexcept
{
    const PowerUpExtras& extras = factory.extras;
    return PowerUpParams{
        bias.value_or(factory.bias), factory.crystal,
        trim.value_or(factory.trim),
        PowerUpExtras{runBias.value_or(extras.runBias),
                      trSize.value_or(extras.trSize),
                      arg9.value_or(extras.arg9)}};
}

}  // namespace radio
