// uses-cert: stamp-file GOLD F9C1-38B1-71E0-60CA
/// @file
/// Identity of the board with the boot state of each chip.

#include "composition/chip_identity_source.hpp"

#include <utility>

namespace composition {
namespace {

/// Only a pass of now verifies the boot of a chip.
// uses-cert: stamp GOLD 4282-381D-C82D-A7DA
boot::ChipState stateOf(const diag::DiagRegistry& registry,
                        diag::PeripheralCheck check)
{
    return registry.reading(check).outcome == diag::Outcome::Passed
               ? boot::ChipState::Verified
               : boot::ChipState::NotVerified;
}

}  // namespace

// uses-cert: stamp GOLD 1E1D-42F8-E73B-F6EF
ChipIdentitySource::ChipIdentitySource(
    const boot::IAppIdentitySource& recorded) noexcept
    : recorded_(recorded)
{
}

// uses-cert: stamp GOLD C1A7-F65D-8273-9050
void ChipIdentitySource::bind(
    const PeripheralDiagnostics& peripherals) noexcept
{
    peripherals_ = &peripherals;
}

// uses-cert: stamp GOLD 96A0-3D52-F775-331E
boot::AppIdentity ChipIdentitySource::identity() const
{
    boot::AppIdentity identity = recorded_.identity();
    identity.chips = chips();
    return identity;
}

// uses-cert: stamp GOLD C74F-75FC-7ACA-4900
boot::ChipStates ChipIdentitySource::chips() const
{
    const diag::DiagRegistry* registry =
        peripherals_ == nullptr ? nullptr : peripherals_->registry();
    if (registry == nullptr) {
        return {};
    }
    return {.si4684 = stateOf(*registry, diag::PeripheralCheck::Radio),
            .adau1452 = stateOf(*registry, diag::PeripheralCheck::Dsp),
            .bt1058 = stateOf(*registry, diag::PeripheralCheck::Bt)};
}

// uses-cert: stamp GOLD 1178-84D4-B4A0-812B
HealthIdentity::HealthIdentity(boot::ImageIdentity image) noexcept
    : cache(std::move(image))
{
}

}  // namespace composition
