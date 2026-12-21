// uses-cert: stamp-file GOLD 91AE-4BCD-77B3-7B8E
/// @file
/// Decoding of the status and fault registers of the BQ25896.
#include "power/charger_status.hpp"

#include "power/bq25896_registers.hpp"

namespace power {

// uses-cert: stamp GOLD 89CD-D107-E4CC-ABE3
ChargerStatus decodeStatus(
    std::uint8_t reg0b, const FaultReading& faults) noexcept
{
    const auto phase = static_cast<ChargePhase>(
        (reg0b & kChargeStatusMask) >> kChargeStatusShift);
    const bool powerGood = (reg0b & kPowerGoodBit) != 0;
    return {phase, powerGood, faults};
}

}  // namespace power
