// uses-cert: stamp-file GOLD 77F0-5C37-56BD-9D53
/// @file
/// The temperature rule of the charge.

#include "power/charge_temperature.hpp"

#include "power/power_constants.hpp"
#include "power/temperature_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 4042-0FD7-2C3B-CFCC
void ChargeTemperatureRule::observe(
    const std::optional<DieTemperature>& reading) noexcept
{
    // A failed read keeps the verdict: a die that was hot must come back
    // past the resume limit before the charge goes on again.
    if (reading.has_value()) {
        last_ = next(*reading);
    }
}

// uses-cert: stamp GOLD 46B5-C75F-5160-8C24
TemperatureVerdict ChargeTemperatureRule::verdict() const noexcept
{
    return last_;
}

// uses-cert: stamp GOLD D937-EF12-7B61-2534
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

// uses-cert: stamp GOLD 5318-4698-11F4-C571
void DieWatch::poll(ICoreTemperature& sensor, core::Instant<core::ms> now)
{
    if (!due(now)) {
        return;
    }
    lastRead_ = now;
    reading_ = sensor.read();
    rule_.observe(reading_);
}

// uses-cert: stamp GOLD 6506-82C2-8DB7-807C
DieNote DieWatch::note() const noexcept
{
    return {reading_, rule_.verdict()};
}

// uses-cert: stamp GOLD 194F-06DA-74F4-37CC
bool DieWatch::due(core::Instant<core::ms> now) const noexcept
{
    return !lastRead_.has_value() || now < *lastRead_ ||
        now - *lastRead_ >= kPowerPoll;
}

}  // namespace power
