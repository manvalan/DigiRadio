// uses-cert: stamp-file GOLD B334-F008-4CB2-DB65
/// @file
/// Ranges and factory values of a sound profile.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace core {

/// Stages of the equalizer of the DSP.
constexpr std::size_t kEqStageCount = 10;

/// The stage no profile may change: the high-pass of the program.
constexpr std::size_t kLockedStage = 0;

/// Hundredths in one unit: the step of a quality factor.
constexpr double kQStepsPerUnit = 100.0;

/// Stages of the equalizer, by number.
// uses-cert: stamp GOLD 59AD-1B4B-9417-CFC7
struct EqStageRange {
    /// First stage.
    static constexpr std::uint8_t kMin = 0;
    /// Last stage.
    static constexpr std::uint8_t kMax = kEqStageCount - 1;
};

/// Centre of a band: the audible frequencies.
// uses-cert: stamp GOLD B94E-58CA-9B97-B725
struct EqFrequencyRange {
    /// Lowest centre.
    static constexpr Quantity<Hz> kMin{20};
    /// Highest centre.
    static constexpr Quantity<Hz> kMax{20000};
};

/// Quality factor of a band, in hundredths.
// uses-cert: stamp GOLD 7A03-81EB-C483-66E7
struct QFactorRange {
    /// Widest band.
    static constexpr Quantity<percent> kMin{10};
    /// Narrowest band.
    static constexpr Quantity<percent> kMax{1000};
};

/// Gain of a band.
// uses-cert: stamp GOLD 10A6-6C8F-7ECF-99B9
struct EqGainRange {
    /// Deepest cut.
    static constexpr Quantity<ddB> kMin{-120};
    /// Highest boost.
    static constexpr Quantity<ddB> kMax{120};
};

/// Level of a source relative to the calibration of its input.
// uses-cert: stamp GOLD F73B-EE5D-F4D2-67C7
struct TrimGainRange {
    /// Softest.
    static constexpr Quantity<ddB> kMin{-240};
    /// Loudest.
    static constexpr Quantity<ddB> kMax{120};
};

/// Bass intensity, as a share of the one compiled in the program.
// uses-cert: stamp GOLD 4BEC-C917-1B76-CA8F
struct BassIntensityRange {
    /// None.
    static constexpr Quantity<percent> kMin{0};
    /// Twice the compiled one.
    static constexpr Quantity<percent> kMax{200};
};

/// Level of a source never touched.
constexpr Quantity<ddB> kFactoryTrim{0};

/// Bass intensity of a profile never touched.
constexpr Quantity<percent> kFactoryBassIntensity{100};

}  // namespace core
