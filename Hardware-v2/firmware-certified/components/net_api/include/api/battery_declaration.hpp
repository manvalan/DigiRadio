// uses-cert: stamp-file GOLD 20CD-A044-FBA0-E8C6
/// @file
/// The two declaration routes behind the identity of the charger
/// (gestione-alimentazione.md, PA.1).
#pragma once

#include "api/battery_endpoint.hpp"
#include "power/bq25896.hpp"
#include "power/identified_battery_fitment.hpp"

namespace api {

/// What the declaration routes are built over; everything outlives them.
// uses-cert: stamp GOLD 3B38-ED6E-6B35-8DBD
struct BatteryDeclarationPorts {
    /// The command layer.
    const commands::CommandDispatcher& dispatcher;
    /// The stored declaration, unguarded.
    power::IBatteryFitment& store;
    /// The charger whose identity guards "a battery is fitted".
    const power::Bq25896& charger;
    /// The command gate.
    const ICommandGate& gate;
};

/// POST /api/battery/fitted/yes and no. Both write the store only through
/// an IdentifiedBatteryFitment, so the routes never reach it bare: "yes" is
/// refused unless the start of the charger identified a BQ25896.
// uses-cert: stamp GOLD CDAA-B82D-2E55-752A
class BatteryDeclaration {
public:
    /// Builds the guard and the two routes over it.
    explicit BatteryDeclaration(const BatteryDeclarationPorts& ports) noexcept;

    /// The routes hold a reference to the guard inside.
    BatteryDeclaration(const BatteryDeclaration&) = delete;
    /// Not assignable either.
    BatteryDeclaration& operator=(const BatteryDeclaration&) = delete;

    /// POST /api/battery/fitted/yes.
    [[nodiscard]] boot::IEndpoint& yes() noexcept;

    /// POST /api/battery/fitted/no.
    [[nodiscard]] boot::IEndpoint& no() noexcept;

private:
    power::IdentifiedBatteryFitment fitment_;
    BatteryFittedEndpoint yes_;
    BatteryFittedEndpoint no_;
};

}  // namespace api
