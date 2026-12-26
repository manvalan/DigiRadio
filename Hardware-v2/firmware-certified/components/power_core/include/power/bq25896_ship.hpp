// uses-cert: stamp-file GOLD 6B64-9BB0-F30D-E790
/// @file
/// The shutdown bits of the BQ25896: BATFET_DLY and BATFET_DIS of REG09.
#pragma once

#include "power/bq25896.hpp"
#include "power/ship_ports.hpp"

namespace power {

/// The battery shutdown over the identified register access of the
/// charger. It writes only BATFET_DLY and BATFET_DIS of REG09, each read
/// back, and reads REG09 and VBUS_GD of REG11; a charger that its start-up
/// did not identify is never written. It runs in the power task, the only
/// writer of the charger.
// uses-cert: stamp GOLD 8883-6027-6A43-81C0
class Bq25896Ship final : public IShipControl {
public:
    /// The charger must outlive this.
    // uses-cert: stamp GOLD 3EC2-CF66-BD65-5B84
    explicit Bq25896Ship(Bq25896& charger) noexcept : charger_{charger} {}

    /// VBUS_GD, read now.
    [[nodiscard]] platform::PlatformResult<VbusPresence> readInput()
        override;

    /// BATFET_DLY set for Delayed, clear for Immediate.
    [[nodiscard]] platform::PlatformStatus armDelay(
        ShipDelay delay) override;

    /// BATFET_DIS set.
    [[nodiscard]] platform::PlatformStatus disableBatfet() override;

    /// BATFET_DIS clear.
    [[nodiscard]] platform::PlatformStatus enableBatfet() override;

    /// BATFET_DLY and BATFET_DIS as REG09 holds them; the other bits read 0.
    [[nodiscard]] platform::PlatformResult<ShipBits> readShipBits()
        override;

private:
    /// Writes the field and reads it back, only on a charger the start-up
    /// identified.
    [[nodiscard]] platform::PlatformStatus writeShip(const FieldWrite& field);

    Bq25896& charger_;
};

}  // namespace power
