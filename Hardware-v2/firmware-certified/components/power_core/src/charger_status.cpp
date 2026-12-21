// uses-cert: stamp-file GOLD 47D9-E596-0EE1-FD5F
/// @file
/// Decoding of the status and fault registers of the BQ25896.
#include "power/charger_status.hpp"

#include "power/bq25896_registers.hpp"

namespace power {

// uses-cert: stamp GOLD BDD7-7F7F-B1EA-A9B3
ChargerStatus decodeStatus(std::uint8_t reg0b, std::uint8_t reg0c) noexcept
{
    const auto phase = static_cast<ChargePhase>(
        (reg0b & kChargeStatusMask) >> kChargeStatusShift);
    const bool powerGood = (reg0b & kPowerGoodBit) != 0;
    return {phase, powerGood, reg0c};
}

}  // namespace power
