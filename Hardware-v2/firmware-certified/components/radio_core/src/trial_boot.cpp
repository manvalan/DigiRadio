// uses-cert: stamp-file GOLD ED83-B779-2A15-1340
/// @file
/// The wrap of the trial image.

#include "radio/trial_boot.hpp"

namespace radio {

// uses-cert: stamp GOLD 4E84-40C0-48D5-FDA1
BootSource TrialBoot::wrap(const IPowerUpSource& factory) noexcept
{
    TrialPowerUp& trial = trial_.emplace(factory);
    return BootSource{trial, &trial};
}

// uses-cert: stamp GOLD F19D-A19E-E751-5884
TrialPowerUp* TrialBoot::trial() noexcept
{
    if (!trial_) {
        return nullptr;
    }
    return &*trial_;
}

}  // namespace radio
