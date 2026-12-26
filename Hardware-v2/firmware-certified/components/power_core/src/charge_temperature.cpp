// uses-cert: stamp-file GOLD 7E89-F83A-2BC7-72E1
/// @file
/// The temperature rule of the charge.

#include "power/charge_temperature.hpp"

#include "power/power_constants.hpp"
#include "power/temperature_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 70D4-26D1-26BC-A940
void ChargeTemperatureRule::observe(
    const std::optional<DieTemperature>& reading) noexcept
{
    // A failed read keeps the verdict: a die that was hot must come back
    // past the resume limit before the charge goes on again.
    if (reading.has_value()) {
        last_ = next(*reading);
    }
}

// uses-cert: stamp GOLD DCF7-641E-7500-F2F3
TemperatureVerdict ChargeTemperatureRule::verdict() const noexcept
{
    return last_;
}

// uses-cert: stamp GOLD 240E-9759-B9FF-A94B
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

// uses-cert: stamp GOLD E181-1BE4-B824-3BED
void DieWatch::poll(ICoreTemperature& sensor, core::Instant<core::ms> now)
{
    if (!due(now)) {
        return;
    }
    lastRead_ = now;
    reading_ = sensor.read();
    rule_.observe(reading_);
}

// uses-cert: stamp GOLD 1E32-BD5F-2BE5-4277
DieNote DieWatch::note() const noexcept
{
    return {.reading = reading_,
            .verdict = rule_.verdict(),
            .calibration = calibration_,
            .corrected = corrected()};
}

// uses-cert: stamp GOLD 872A-DA5C-E1AA-A27D
void DieWatch::calibrate(const DieCalibration& found) noexcept
{
    calibration_ = found;
}

// uses-cert: stamp GOLD 4581-13B2-507D-76C2
std::optional<core::Temperature<core::ddegC>> DieWatch::corrected()
    const noexcept
{
    if (!reading_ || !calibration_.offset) {
        return std::nullopt;
    }
    const auto raw = core::convertTo<core::ddegC>(reading_->fromOrigin());
    return core::Temperature<core::ddegC>{raw - *calibration_.offset};
}

// uses-cert: stamp GOLD 674A-C988-5E74-5E70
bool DieWatch::due(core::Instant<core::ms> now) const noexcept
{
    return !lastRead_.has_value() || now < *lastRead_ ||
        now - *lastRead_ >= kPowerPoll;
}

}  // namespace power
