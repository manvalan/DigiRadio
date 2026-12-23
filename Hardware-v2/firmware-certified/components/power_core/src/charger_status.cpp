// uses-cert: stamp-file GOLD 2418-94D1-48B9-21F1
/// @file
/// Decoding of the status and fault registers of the BQ25896.
#include "power/charger_status.hpp"

#include "power/bq25896_registers.hpp"

namespace power {

// uses-cert: stamp GOLD 30DD-7133-14A9-830A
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

// uses-cert: stamp GOLD 07E5-FE78-28BF-EC74
InputSource inputSourceOf(ChargerByte reg0b) noexcept
{
    const auto code = static_cast<std::uint8_t>(
        (reg0b.value() & kVbusStatusMask.value()) >> kVbusStatusShift);
    switch (code) {
    case kVbusNoInputCode:
        return InputSource::None;
    case kVbusUsbHostCode:
        return InputSource::UsbHost;
    case kVbusAdapterCode:
        return InputSource::Adapter;
    case kVbusOtgCode:
        return InputSource::Otg;
    default:
        return InputSource::Unknown;
    }
}

}  // namespace power
