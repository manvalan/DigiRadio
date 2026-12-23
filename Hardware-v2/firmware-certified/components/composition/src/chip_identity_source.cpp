// uses-cert: stamp-file GOLD 06F5-FBA3-F88E-E1A1
/// @file
/// Identity of the board with the boot state of each chip.

#include "composition/chip_identity_source.hpp"

#include <utility>

namespace composition {
namespace {

/// Only a pass of now verifies the boot of a chip.
// uses-cert: stamp GOLD 73EC-3F9B-01A0-7CF1
boot::ChipState stateOf(const diag::DiagRegistry& registry,
                        diag::PeripheralCheck check)
{
    return registry.reading(check).outcome == diag::Outcome::Passed
               ? boot::ChipState::Verified
               : boot::ChipState::NotVerified;
}

}  // namespace

// uses-cert: stamp GOLD 54A1-B543-3D1E-7247
ChipIdentitySource::ChipIdentitySource(
    const boot::IAppIdentitySource& recorded) noexcept
    : recorded_(recorded)
{
}

// uses-cert: stamp GOLD BB2D-8ACB-CD2D-6664
void ChipIdentitySource::bind(
    const PeripheralDiagnostics& peripherals) noexcept
{
    peripherals_ = &peripherals;
}

// uses-cert: stamp GOLD F61B-3D4F-014B-CA9E
boot::AppIdentity ChipIdentitySource::identity() const
{
    boot::AppIdentity identity = recorded_.identity();
    identity.chips = chips();
    return identity;
}

// uses-cert: stamp GOLD 756F-01BC-D2DC-FAE7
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

// uses-cert: stamp GOLD 3387-22FC-3640-8D17
HealthIdentity::HealthIdentity(boot::ImageIdentity image) noexcept
    : cache(std::move(image))
{
}

}  // namespace composition
