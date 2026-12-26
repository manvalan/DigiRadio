// uses-cert: stamp-file GOLD A344-06C0-3065-8EF7
/// @file
/// BATFET_DLY and BATFET_DIS of the BQ25896.

#include "power/bq25896_ship.hpp"

#include <cstdint>
#include <expected>

namespace power {

namespace {

/// The field of one shutdown bit, set or clear.
// uses-cert: stamp GOLD DB36-CFEE-67E7-0D94
FieldWrite shipField(ChargerByte bit, ChargerByte content) noexcept
{
    return FieldWrite::within(kRegBatfet, bit, content);
}

}  // namespace

// uses-cert: stamp GOLD 280F-E7C5-19E1-D11E
platform::PlatformResult<VbusPresence> Bq25896Ship::readInput()
{
    return charger_.adc().vbus();
}

// uses-cert: stamp GOLD 84E6-7F7D-FE86-CB01
platform::PlatformStatus Bq25896Ship::armDelay(ShipDelay delay)
{
    const ChargerByte content =
        delay == ShipDelay::Delayed ? kBatfetDelayBit : ChargerByte{0};
    return writeShip(shipField(kBatfetDelayBit, content));
}

// uses-cert: stamp GOLD 1140-349D-2AFC-46E0
platform::PlatformStatus Bq25896Ship::disableBatfet()
{
    return writeShip(shipField(kBatfetDisableBit, kBatfetDisableBit));
}

// uses-cert: stamp GOLD B3D3-4735-3E4B-FF51
platform::PlatformStatus Bq25896Ship::enableBatfet()
{
    return writeShip(shipField(kBatfetDisableBit, ChargerByte{0}));
}

// uses-cert: stamp GOLD 2888-71FF-9DF8-5DAE
platform::PlatformStatus Bq25896Ship::writeShip(const FieldWrite& field)
{
    // Only a charger the start-up identified is written (condition C13).
    if (charger_.bootIdentity() != BootIdentity::Identified) {
        return std::unexpected(platform::PlatformError::ChargerNotIdentified);
    }
    return charger_.io_.update(field);
}

// uses-cert: stamp GOLD 1A85-9C06-0E3D-8676
platform::PlatformResult<ShipBits> Bq25896Ship::readShipBits()
{
    return charger_.io_.read(kRegBatfet).transform([](ChargerByte raw) {
        return ShipBits{static_cast<std::uint8_t>(raw.value() &
                                                  kShipBitsMask.value())};
    });
}

}  // namespace power
