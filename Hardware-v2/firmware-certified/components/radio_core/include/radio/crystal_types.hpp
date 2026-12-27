// uses-cert: stamp-file GOLD E876-E59C-65F3-B687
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

/// Range of IBIAS_RUN (ARG13).
// uses-cert: stamp GOLD CFFA-B35B-58FB-1CEC
struct CrystalRunBiasRange {
    /// Smallest value: the chip keeps IBIAS.
    static constexpr std::uint8_t kMin = 0;
    /// Largest value.
    static constexpr std::uint8_t kMax = kCrystalRunBiasMax;
};

/// Range of TR_SIZE (ARG2 bits 3:0).
// uses-cert: stamp GOLD 7CAE-7729-2701-427C
struct TrSizeRange {
    /// Smallest value.
    static constexpr std::uint8_t kMin = 0;
    /// Largest value.
    static constexpr std::uint8_t kMax = kTrSizeMax;
};

/// Range of ARG9, a byte AN649 does not describe.
// uses-cert: stamp GOLD D7F9-F611-31E8-3F20
struct PowerUpArg9Range {
    /// Smallest value.
    static constexpr std::uint8_t kMin = 0;
    /// Largest value.
    static constexpr std::uint8_t kMax = kPowerUpArg9Max;
};

/// Bias current of the running oscillator, in steps of 10 uA.
using CrystalRunBias = core::Bounded<std::uint8_t, CrystalRunBiasRange>;

/// Size of the crystal oscillator core (TR_SIZE).
using TrSize = core::Bounded<std::uint8_t, TrSizeRange>;

/// The ninth argument of POWER_UP.
using PowerUpArg9 = core::Bounded<std::uint8_t, PowerUpArg9Range>;

/// The POWER_UP values that calibration does not touch.
// uses-cert: stamp GOLD D4A3-6195-897B-9711
struct PowerUpExtras {
    /// IBIAS_RUN (ARG13).
    CrystalRunBias runBias;
    /// TR_SIZE (ARG2 bits 3:0).
    TrSize trSize;
    /// ARG9.
    PowerUpArg9 arg9;

    /// Same three values.
    [[nodiscard]] constexpr bool operator==(
        const PowerUpExtras&) const noexcept = default;
};

/// The values every board boots with.
constexpr PowerUpExtras kFactoryExtras{
    CrystalRunBias::fixed(kFactoryRunBias),
    TrSize::fixed(kFactoryTrSize),
    PowerUpArg9::fixed(kFactoryArg9)};

/// Crystal data that POWER_UP needs.
// uses-cert: stamp GOLD 1902-8BEB-FE26-4B78
struct PowerUpParams {
    /// Bias current of the crystal oscillator.
    CrystalBias bias;
    /// Frequency of the crystal.
    CrystalFrequency crystal;
    /// Trim capacitor setting.
    CrystalTrim trim;
    /// The values calibration does not touch.
    PowerUpExtras extras = kFactoryExtras;

    /// Same four values.
    [[nodiscard]] constexpr bool operator==(
        const PowerUpParams&) const noexcept = default;
};

/// The values of a board that was not calibrated.
constexpr PowerUpParams kDefaultPowerUp{
    CrystalBias::fixed(kDefaultCrystalBias),
    CrystalFrequency::fixed(kCrystalNominal),
    CrystalTrim::fixed(kDefaultCrystalTrim)};

}  // namespace radio
