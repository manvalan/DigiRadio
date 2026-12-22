// uses-cert: stamp-file GOLD 3646-A512-9561-95BF
/// @file
/// Debounce of the PWR_ALERT line.
#include "power/power_alert.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 3014-FB9B-8A54-7FE1
void PowerAlert::sample(std::uint32_t nowMs)
{
    const auto level = alertPin_.readLevel();
    if (!level.has_value()) {
        restart(AlertState::Unknown);
    } else if (*level != core::PinLevel::Low) {
        restart(AlertState::Idle);
    } else {
        holdLow(nowMs);
    }
}

// uses-cert: stamp GOLD 6D2C-6E3C-F562-B9FE
AlertState PowerAlert::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD 4FDB-4E6F-4F64-01EE
bool PowerAlert::active() const noexcept
{
    return state_ == AlertState::Active;
}

// uses-cert: stamp GOLD 813F-AF6D-ECBD-6059
void PowerAlert::restart(AlertState state) noexcept
{
    lowSinceMs_.reset();
    state_ = state;
}

// uses-cert: stamp GOLD A977-C55B-99EC-81EB
void PowerAlert::holdLow(std::uint32_t nowMs) noexcept
{
    if (!lowSinceMs_.has_value()) {
        lowSinceMs_ = nowMs;
    }
    // Unsigned subtraction gives the elapsed time across a clock wrap.
    if (nowMs - *lowSinceMs_ >= kAlertDebounceMs) {
        state_ = AlertState::Active;
    }
}

}  // namespace power
