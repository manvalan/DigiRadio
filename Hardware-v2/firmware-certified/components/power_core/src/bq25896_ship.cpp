// uses-cert: stamp-file GOLD 35C3-C373-D5AB-3CAD
/// @file
/// Ship mode of the BQ25896: the BATFET opened, the board off its cell.
#include "power/bq25896_ship.hpp"

#include "power/bq25896_adc.hpp"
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

// uses-cert: stamp GOLD F8CD-F7E9-D7C0-2607
platform::PlatformResult<ShipOutcome> Bq25896Ship::enter(ShipDelay delay)
{
    if (const auto blocked = inputBlock()) {
        return *blocked;
    }
    const platform::PlatformStatus timed = io_.update(FieldWrite::within(
        kRegMiscOperation, kBatfetDelayBit, delayBits(delay)));
    if (!timed.has_value()) {
        return std::unexpected(timed.error());
    }
    if (const auto blocked = inputBlock()) {
        return *blocked;
    }
    const platform::PlatformStatus off = io_.update(FieldWrite::within(
        kRegMiscOperation, kBatfetOffBit, kBatfetOffBit));
    if (!off.has_value()) {
        return std::unexpected(off.error());
    }
    return ShipOutcome::Armed;
}

// uses-cert: stamp GOLD 3008-2860-08FD-8E34
platform::PlatformStatus Bq25896Ship::leave()
{
    return io_.update(FieldWrite::within(
        kRegMiscOperation, kBatfetOffBit, ChargerByte{0}));
}

// uses-cert: stamp GOLD DF5B-9A63-3A92-F993
platform::PlatformStatus Bq25896Ship::reconnect()
{
    const auto misc = io_.read(kRegMiscOperation);
    if (!misc.has_value()) {
        return std::unexpected(misc.error());
    }
    if ((misc->value() & kBatfetOffBit.value()) == 0) {
        return {};
    }
    return leave();
}

// uses-cert: stamp GOLD EFCD-D096-7CE3-1F9F
std::optional<ShipOutcome> Bq25896Ship::inputBlock()
{
    const auto input = Bq25896Adc{io_}.vbus();
    if (!input.has_value()) {
        return ShipOutcome::InputUnread;
    }
    if (*input == VbusPresence::Present) {
        return ShipOutcome::InputPresent;
    }
    return std::nullopt;
}

}  // namespace power
