// uses-cert: stamp-file GOLD D476-B131-3D7D-DDB6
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

/// The values without the NVS record that the rigs read at the start: the
/// boot values, as if an EEPROM record held them.
constexpr radio::ResolvedCrystal kFallbackResolved{
    kBootParams, radio::CrystalOrigin::Eeprom, radio::RecordState::Absent,
    radio::RecordState::Valid};

/// A source the test can change between two boots.
// uses-cert: stamp GOLD B474-FCA6-7089-0FB3
class FixedPowerUp final : public radio::IPowerUpSource {
public:
    /// What the next boot gets.
    radio::PowerUpParams params = kBootParams;

    /// See the interface.
    // uses-cert: stamp GOLD 34CA-10C7-596A-883E
    [[nodiscard]] radio::PowerUpParams powerUp() const noexcept override
    {
        return params;
    }
};

}  // namespace radio_test
