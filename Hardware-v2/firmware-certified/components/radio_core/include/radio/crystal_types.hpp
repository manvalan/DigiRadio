// uses-cert: stamp-file GOLD 8CD1-2891-3F12-8184
/// @file
/// The crystal values of POWER_UP, each inside the range the chip accepts.
#pragma once

#include <cstdint>

#include "core/bounded.hpp"
#include "core/quantity.hpp"
#include "radio/crystal_constants.hpp"

namespace radio {

/// Range of IBIAS.
// uses-cert: stamp GOLD D02F-B5EC-AF2E-069C
struct CrystalBiasRange {
    /// Smallest value.
    static constexpr std::uint8_t kMin = 0;
    /// Largest value.
    static constexpr std::uint8_t kMax = kCrystalBiasMax;
};

/// Range of CTUN.
// uses-cert: stamp GOLD 3CAD-AE6F-366A-4C41
struct CrystalTrimRange {
    /// Smallest value.
    static constexpr std::uint8_t kMin = 0;
    /// Largest value.
    static constexpr std::uint8_t kMax = kCrystalTrimMax;
};

/// Range of the crystal frequency declared to the chip.
// uses-cert: stamp GOLD 7B02-6869-C313-1837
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
// uses-cert: stamp GOLD 9832-EDB3-43BE-7AA1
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
