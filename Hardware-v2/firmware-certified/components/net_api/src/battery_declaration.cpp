// uses-cert: stamp-file GOLD 1B3E-B8A2-7638-135D
/// @file
/// Construction of the declaration routes.
#include "api/battery_declaration.hpp"

namespace api {

// uses-cert: stamp GOLD DD4E-7863-1F63-4DB7
BatteryDeclaration::BatteryDeclaration(
    const BatteryDeclarationPorts& ports) noexcept
    : fitment_(ports.store, ports.charger),
      yes_({ports.dispatcher, fitment_, ports.gate},
           power::BatteryFitted::Yes),
      no_({ports.dispatcher, fitment_, ports.gate}, power::BatteryFitted::No)
{
}

// uses-cert: stamp GOLD B87F-286F-DBA5-F4AF
boot::IEndpoint& BatteryDeclaration::yes() noexcept
{
    return yes_;
}

// uses-cert: stamp GOLD C721-8C89-52E9-5B1C
boot::IEndpoint& BatteryDeclaration::no() noexcept
{
    return no_;
}

}  // namespace api
