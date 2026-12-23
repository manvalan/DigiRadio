// uses-cert: stamp-file GOLD 8116-EE15-D602-81A6
/// @file
/// Construction of the declaration routes.
#include "api/battery_declaration.hpp"

namespace api {

// uses-cert: stamp GOLD 8701-CFDB-9C8D-B726
BatteryDeclaration::BatteryDeclaration(
    const BatteryDeclarationPorts& ports) noexcept
    : fitment_(ports.store, ports.charger),
      yes_({ports.dispatcher, fitment_, ports.gate},
           power::BatteryFitted::Yes),
      no_({ports.dispatcher, fitment_, ports.gate}, power::BatteryFitted::No)
{
}

// uses-cert: stamp GOLD C2BA-21BD-0669-99B2
boot::IEndpoint& BatteryDeclaration::yes() noexcept
{
    return yes_;
}

// uses-cert: stamp GOLD A04E-C853-EDA3-1DE9
boot::IEndpoint& BatteryDeclaration::no() noexcept
{
    return no_;
}

}  // namespace api
