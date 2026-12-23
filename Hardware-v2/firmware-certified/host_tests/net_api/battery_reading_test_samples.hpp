// uses-cert: stamp-file GOLD 0633-AC9C-02BF-7057
/// @file
/// Statuses the tests of the battery reading start from.
#pragma once

#include "battery_reading_test_constants.hpp"
#include "power/power_status.hpp"

namespace api_test {

/// ADC results with these charge and input values.
// uses-cert: stamp GOLD 14A5-62DB-72B1-7908
inline power::ChargerMeasurements measuredOf(
    std::int32_t inputMv, std::int32_t chargeMa)
{
    return {.battery = core::Voltage<core::mV>{kBatvMv},
            .system = core::Voltage<core::mV>{kSysvMv},
            .input = core::Voltage<core::mV>{inputMv},
            .charge = core::Current<core::mA>{chargeMa}};
}

/// A charger on battery only, without faults, with its ADC read.
// uses-cert: stamp GOLD 4EC0-4F77-0DF5-A772
inline power::ChargerReading batteryOnlyReading()
{
    return {.status = {power::ChargePhase::NotCharging,
                       power::InputPower::NotGood, {}},
            .vbus = power::VbusPresence::Absent,
            .measured = measuredOf(kNoVbusvMv, 0)};
}

/// Both chips read, on battery only.
// uses-cert: stamp GOLD BA44-312B-2A0F-13DF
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
