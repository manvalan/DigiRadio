/// @file
/// Decoding of the status and fault registers of the BQ25896.
#include "power/charger_status.hpp"

#include "power/bq25896_registers.hpp"

namespace power {

ChargerStatus decodeStatus(std::uint8_t reg0b, std::uint8_t reg0c) noexcept
{
    const auto phase = static_cast<ChargePhase>(
        (reg0b & kChargeStatusMask) >> kChargeStatusShift);
    const bool powerGood = (reg0b & kPowerGoodBit) != 0;
    return {phase, powerGood, reg0c};
}

}  // namespace power
