// uses-cert: stamp-file GOLD 12A8-C5E6-3747-9BC0
/// @file
/// Ship mode of the BQ25896: the BATFET opened, the board off its cell.
#include "power/bq25896_ship.hpp"

#include "power/bq25896_registers.hpp"
#include "power/field_write.hpp"

namespace power {

namespace {

/// BATFET_DLY of the delay.
// uses-cert: stamp GOLD 1F8B-86F3-60BB-19AB
ChargerByte delayBits(ShipDelay delay) noexcept
{
    return delay == ShipDelay::Delayed ? kBatfetDelayBit : ChargerByte{0};
}

}  // namespace

// uses-cert: stamp GOLD 4081-482D-D95E-1DF4
platform::PlatformStatus Bq25896Ship::enter(ShipDelay delay)
{
    const platform::PlatformStatus timed = io_.update(FieldWrite::within(
        kRegMiscOperation, kBatfetDelayBit, delayBits(delay)));
    if (!timed.has_value()) {
        return timed;
    }
    return io_.update(FieldWrite::within(
        kRegMiscOperation, kBatfetOffBit, kBatfetOffBit));
}

// uses-cert: stamp GOLD 09B0-CCA8-D415-2882
platform::PlatformStatus Bq25896Ship::leave()
{
    return io_.update(FieldWrite::within(
        kRegMiscOperation, kBatfetOffBit, ChargerByte{0}));
}

}  // namespace power
