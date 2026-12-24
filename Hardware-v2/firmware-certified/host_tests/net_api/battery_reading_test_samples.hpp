// uses-cert: stamp-file GOLD D039-5E4D-7BAD-3AF9
/// @file
/// Statuses the tests of the battery reading start from.
#pragma once

#include "battery_reading_test_constants.hpp"
#include "power/power_status.hpp"

namespace api_test {

/// ADC results with these charge and input values.
// uses-cert: stamp GOLD CB3B-B72B-95FB-C497
inline power::ChargerMeasurements measuredOf(
    std::int32_t inputMv, std::int32_t chargeMa)
{
    return {.battery = core::Voltage<core::mV>{kBatvMv},
            .system = core::Voltage<core::mV>{kSysvMv},
            .input = core::Voltage<core::mV>{inputMv},
            .charge = core::Current<core::mA>{chargeMa}};
}

/// A charger on battery only, without faults, with its ADC read.
// uses-cert: stamp GOLD 2973-D215-362C-1845
inline power::ChargerReading batteryOnlyReading()
{
    return {.status = {power::ChargePhase::NotCharging,
                       power::InputPower::NotGood, {}},
            .vbus = power::VbusPresence::Absent,
            .measured = measuredOf(kNoVbusvMv, 0)};
}

/// Both chips read, on battery only.
// uses-cert: stamp GOLD F275-DFD8-EB95-5F08
inline power::PowerStatus batteryOnlyStatus()
{
    power::PowerStatus status;
    status.gauge = power::GaugePresence::Present;
    status.level = power::BatteryLevel{
        core::Voltage<core::mV>{kCellMv},
        power::StateOfCharge{kOverFullSoc}};
    status.reading = batteryOnlyReading();
    return status;
}

}  // namespace api_test
