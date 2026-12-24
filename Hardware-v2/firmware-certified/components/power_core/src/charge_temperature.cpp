// uses-cert: stamp-file GOLD F9B4-FBC7-C227-04F2
/// @file
/// The temperature rule of the charge.

#include "power/charge_temperature.hpp"

#include "power/temperature_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 1A79-4231-20CD-3472
void ChargeTemperatureRule::observe(
    const std::optional<DieTemperature>& reading) noexcept
{
    last_ = reading.has_value() ? next(*reading)
                                : TemperatureVerdict::Unknown;
}

// uses-cert: stamp GOLD 72D5-0D13-2399-5482
TemperatureVerdict ChargeTemperatureRule::verdict() const noexcept
{
    return last_;
}

// uses-cert: stamp GOLD 2F94-5A90-DE7A-9C8D
TemperatureVerdict ChargeTemperatureRule::next(
    DieTemperature reading) const noexcept
{
    if (reading < kChargeColdStop ||
        (last_ == TemperatureVerdict::TooCold &&
         reading <= kChargeColdResume)) {
        return TemperatureVerdict::TooCold;
    }
    if (reading > kChargeHotStop ||
        (last_ == TemperatureVerdict::TooHot && reading >= kChargeHotResume)) {
        return TemperatureVerdict::TooHot;
    }
    return TemperatureVerdict::Allowed;
}

}  // namespace power
