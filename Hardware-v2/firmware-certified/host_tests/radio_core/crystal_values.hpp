// uses-cert: stamp-file GOLD C1A9-85E9-5FB4-D2D3
/// @file
/// The typed crystal values that the boot rigs give the loader.
#pragma once

#include "boot_test_constants.hpp"
#include "radio/crystal_resolver.hpp"
#include "radio/crystal_types.hpp"
#include "radio/power_up_source.hpp"

namespace radio_test {

/// The crystal values of the boot tests.
constexpr radio::PowerUpParams kBootParams{
    radio::CrystalBias::fixed(kBootIbias),
    radio::CrystalFrequency::fixed(
        core::Frequency<core::Hz>(kBootXtalHz)),
    radio::CrystalTrim::fixed(kBootCtun)};

/// The boot values as resolved from no record.
constexpr radio::ResolvedCrystal kBootResolved{
    kBootParams, radio::CrystalOrigin::Default, radio::RecordState::Absent,
    radio::RecordState::Absent};

/// A source the test can change between two boots.
// uses-cert: stamp GOLD A57B-5E93-CAD9-5F30
class FixedPowerUp final : public radio::IPowerUpSource {
public:
    /// What the next boot gets.
    radio::PowerUpParams params = kBootParams;

    /// See the interface.
    // uses-cert: stamp GOLD F83D-3403-1A41-43C1
    [[nodiscard]] radio::PowerUpParams powerUp() const noexcept override
    {
        return params;
    }
};

}  // namespace radio_test
