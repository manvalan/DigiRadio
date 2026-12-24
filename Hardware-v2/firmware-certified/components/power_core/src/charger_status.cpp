// uses-cert: stamp-file GOLD 2901-C660-E9EF-ED95
/// @file
/// Decoding of the status and fault registers of the BQ25896.
#include "power/charger_status.hpp"

#include "power/bq25896_registers.hpp"

namespace power {

// uses-cert: stamp GOLD CEB3-D04D-4DEB-6C2B
ChargerStatus decodeStatus(
    ChargerByte reg0b, const FaultReading& faults) noexcept
{
    const auto phase = static_cast<ChargePhase>(
        (reg0b.value() & kChargeStatusMask.value()) >>
        kChargeStatusShift);
    const bool good = (reg0b.value() & kPowerGoodBit.value()) != 0;
    return {phase, good ? InputPower::Good : InputPower::NotGood, faults,
            inputSourceOf(reg0b)};
}

// uses-cert: stamp GOLD 3C5D-29A3-A1B5-E79C
InputSource inputSourceOf(ChargerByte reg0b) noexcept
{
    switch ((reg0b.value() & kInputSourceMask.value()) >> kInputSourceShift) {
    case kInputNoneCode:
        return InputSource::None;
    case kInputUsbHostCode:
        return InputSource::UsbHost;
    case kInputAdapterCode:
        return InputSource::Adapter;
    case kInputOtgCode:
        return InputSource::Otg;
    default:
        return InputSource::Other;
    }
}

// uses-cert: stamp GOLD 27F1-0418-6FF8-642E
ChargerRegulation regulationOf(ChargerByte reg0e, ChargerByte reg13) noexcept
{
    const bool hot = (reg0e.value() & kThermalRegulationBit.value()) != 0;
    const bool voltage = (reg13.value() & kVoltageDpmBit.value()) != 0;
    const bool current = (reg13.value() & kCurrentDpmBit.value()) != 0;
    InputLimit input = voltage ? InputLimit::Voltage : InputLimit::None;
    if (current) {
        input = voltage ? InputLimit::Both : InputLimit::Current;
    }
    return {hot ? DieRegulation::Regulating : DieRegulation::Normal, input};
}

}  // namespace power
