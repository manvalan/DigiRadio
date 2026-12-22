// uses-cert: stamp-file GOLD 7111-9E79-246D-7C27
/// @file
/// Decoding of the status and fault registers of the BQ25896.
#include "power/charger_status.hpp"

#include "power/bq25896_registers.hpp"

namespace power {

// uses-cert: stamp GOLD D956-1FBD-13C2-BBE8
ChargerStatus decodeStatus(
    std::uint8_t reg0b, const FaultReading& faults) noexcept
{
    const auto phase = static_cast<ChargePhase>(
        (reg0b & kChargeStatusMask.value()) >> kChargeStatusShift);
    const bool powerGood = (reg0b & kPowerGoodBit.value()) != 0;
    return {phase, powerGood, faults};
}

}  // namespace power
