// uses-cert: stamp-file GOLD 8D17-15C2-5642-1104
/// @file
/// Decoding of the status and fault registers of the BQ25896.
#include "power/charger_status.hpp"

#include "power/bq25896_registers.hpp"

namespace power {

// uses-cert: stamp GOLD 1865-E425-9D5E-569D
ChargerStatus decodeStatus(
    ChargerByte reg0b, const FaultReading& faults) noexcept
{
    const auto phase = static_cast<ChargePhase>(
        (reg0b.value() & kChargeStatusMask.value()) >>
        kChargeStatusShift);
    const bool good = (reg0b.value() & kPowerGoodBit.value()) != 0;
    return {phase, good ? InputPower::Good : InputPower::NotGood, faults};
}

}  // namespace power
