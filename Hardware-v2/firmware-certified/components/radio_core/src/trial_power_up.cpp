// uses-cert: stamp-file GOLD DAEB-194B-DE7B-6915
/// @file
/// The POWER_UP source of the trial image.

#include "radio/trial_power_up.hpp"

namespace radio {

// uses-cert: stamp GOLD 5D8A-58B0-E00A-85C8
TrialPowerUp::TrialPowerUp(const IPowerUpSource& factory) noexcept
    : factory_(factory)
{
}

// uses-cert: stamp GOLD 4B76-31B0-E4B7-0FD2
void TrialPowerUp::adopt(const PowerUpTrial& trial) noexcept
{
    const std::scoped_lock lock(mutex_);
    state_ = PowerUpTrialState{trial, std::nullopt};
}

// uses-cert: stamp GOLD 136C-83E4-D151-AB50
void TrialPowerUp::clear() noexcept
{
    const std::scoped_lock lock(mutex_);
    state_ = PowerUpTrialState{};
}

// uses-cert: stamp GOLD D75D-876E-41D3-84A8
PowerUpTrialState TrialPowerUp::state() const noexcept
{
    const std::scoped_lock lock(mutex_);
    return state_;
}

// uses-cert: stamp GOLD 68CB-6C22-CE81-D384
PowerUpParams TrialPowerUp::factory() const noexcept
{
    return factory_.powerUp();
}

// uses-cert: stamp GOLD EAF2-E4FA-5025-B8B9
PowerUpParams TrialPowerUp::powerUp() const noexcept
{
    const std::scoped_lock lock(mutex_);
    return state_.pending.over(factory_.powerUp());
}

// uses-cert: stamp GOLD BA48-BB9C-8FCC-FC2C
bool TrialPowerUp::fallBack(RadioError error) noexcept
{
    const std::scoped_lock lock(mutex_);
    if (state_.pending.empty()) {
        return false;
    }
    state_.fallback = PowerUpFallback{state_.pending, error};
    state_.pending = PowerUpTrial{};
    return true;
}

}  // namespace radio
