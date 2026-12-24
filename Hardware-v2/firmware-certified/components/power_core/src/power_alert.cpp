// uses-cert: stamp-file GOLD 9FAE-0C5B-2DDB-3D74
/// @file
/// Debounce of the PWR_ALERT line.
#include "power/power_alert.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD F1DA-749A-D1AE-4D5C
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

// uses-cert: stamp GOLD 2360-4C22-849B-0FD6
AlertState PowerAlert::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD 0DDB-9CD7-4D4F-DCD7
bool PowerAlert::active() const noexcept
{
    return state_ == AlertState::Active;
}

// uses-cert: stamp GOLD 6269-4E93-A491-6A6B
void PowerAlert::restart(AlertState state) noexcept
{
    lowSinceMs_.reset();
    state_ = state;
}

// uses-cert: stamp GOLD 378D-B772-E3B1-5A49
void PowerAlert::holdLow(std::uint32_t nowMs) noexcept
{
    if (!lowSinceMs_.has_value()) {
        lowSinceMs_ = nowMs;
    }
    // Unsigned subtraction gives the elapsed time across a clock wrap.
    if (nowMs - *lowSinceMs_ >= kAlertDebounce.value()) {
        state_ = AlertState::Active;
    }
}

}  // namespace power
