// uses-cert: stamp-file GOLD 5737-FA24-3146-EB35
/// @file
/// The crystal values of POWER_UP, each inside the range the chip accepts.
#pragma once

#include <cstdint>

#include "core/bounded.hpp"
#include "core/quantity.hpp"
#include "radio/crystal_constants.hpp"

namespace radio {

/// Range of IBIAS.
// uses-cert: stamp GOLD B5BD-E760-30A4-1F25
struct CrystalBiasRange {
    /// Smallest value.
    static constexpr std::uint8_t kMin = 0;
    /// Largest value.
    static constexpr std::uint8_t kMax = kCrystalBiasMax;
};

/// Range of CTUN.
// uses-cert: stamp GOLD 3B07-DACC-3EC0-507E
struct CrystalTrimRange {
    /// Smallest value.
    static constexpr std::uint8_t kMin = 0;
    /// Largest value.
    static constexpr std::uint8_t kMax = kCrystalTrimMax;
};

/// Range of the crystal frequency declared to the chip.
// uses-cert: stamp GOLD 04EC-4777-0A19-10CD
struct CrystalFrequencyRange {
    /// Lowest frequency.
    static constexpr core::Frequency<core::Hz> kMin =
        kCrystalNominal - kCrystalSpread;
    /// Highest frequency.
    static constexpr core::Frequency<core::Hz> kMax =
        kCrystalNominal + kCrystalSpread;
};

/// Bias current of the crystal oscillator, in steps of 10 uA.
using CrystalBias = core::Bounded<std::uint8_t, CrystalBiasRange>;

/// Trim capacitor setting of the crystal (CTUN).
using CrystalTrim = core::Bounded<std::uint8_t, CrystalTrimRange>;

/// Frequency of the crystal as declared to the chip.
using CrystalFrequency =
    core::Bounded<core::Frequency<core::Hz>, CrystalFrequencyRange>;

/// Crystal data that POWER_UP needs.
// uses-cert: stamp GOLD 69FB-632A-9EE5-D43A
struct PowerUpParams {
    /// Bias current of the crystal oscillator.
    CrystalBias bias;
    /// Frequency of the crystal.
    CrystalFrequency crystal;
    /// Trim capacitor setting.
    CrystalTrim trim;

    /// Same three values.
    [[nodiscard]] constexpr bool operator==(
        const PowerUpParams&) const noexcept = default;
};

/// The values of a board that was not calibrated.
constexpr PowerUpParams kDefaultPowerUp{
    CrystalBias::fixed(kDefaultCrystalBias),
    CrystalFrequency::fixed(kCrystalNominal),
    CrystalTrim::fixed(kDefaultCrystalTrim)};

}  // namespace radio
