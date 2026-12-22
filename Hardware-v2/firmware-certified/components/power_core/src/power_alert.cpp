// uses-cert: stamp-file GOLD 3F8E-F52F-6689-091F
/// @file
/// Debounce of the PWR_ALERT line.
#include "power/power_alert.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD CD71-E8E2-F18C-D00E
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

// uses-cert: stamp GOLD F108-F521-B340-00BB
AlertState PowerAlert::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD 67FA-5141-F922-8013
bool PowerAlert::active() const noexcept
{
    return state_ == AlertState::Active;
}

// uses-cert: stamp GOLD 6CF6-9C09-899C-7011
void PowerAlert::restart(AlertState state) noexcept
{
    lowSinceMs_.reset();
    state_ = state;
}

// uses-cert: stamp GOLD 5774-2F55-1AA9-84B5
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
