// uses-cert: stamp-file GOLD 30B7-C846-8454-A40D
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

// uses-cert: stamp GOLD 4F80-BA92-BA19-67B7
void DieWatch::poll(ICoreTemperature& sensor, core::Instant<core::ms> now)
{
    if (!due(now)) {
        return;
    }
    lastRead_ = now;
    reading_ = sensor.read();
    rule_.observe(reading_);
}

// uses-cert: stamp GOLD 8DB1-207C-C119-6168
DieNote DieWatch::note() const noexcept
{
    return {reading_, rule_.verdict()};
}

// uses-cert: stamp GOLD 2FC6-1588-24FC-C8CA
bool DieWatch::due(core::Instant<core::ms> now) const noexcept
{
    return !lastRead_.has_value() || now < *lastRead_ ||
        now - *lastRead_ >= kPowerPoll;
}

}  // namespace power
