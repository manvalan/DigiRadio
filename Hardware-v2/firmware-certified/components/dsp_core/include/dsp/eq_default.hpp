// uses-cert: stamp-file GOLD 5018-2DD3-E79C-F2E7
/// @file
/// Types of the sound of the DSP program as downloaded. Local to dsp_core,
/// to be moved to the common typed units of core once they exist.
#pragma once

namespace dsp {

/// Centre or corner frequency of a filter.
// uses-cert: stamp GOLD 6770-992F-E584-D6C7
class EqCentre {
public:
    /// The frequency in Hz.
    // uses-cert: stamp GOLD 547E-3E5F-5BCA-FE0B
    constexpr explicit EqCentre(double hertz) noexcept : hertz_(hertz) {}

    /// Hz.
    // uses-cert: stamp GOLD 320F-52D4-1236-182D
    [[nodiscard]] constexpr double hertz() const noexcept { return hertz_; }

private:
    double hertz_;
};

/// Quality factor of a filter.
// uses-cert: stamp GOLD B751-F1F1-0ECA-171A
class EqQuality {
public:
    /// A pure number.
    // uses-cert: stamp GOLD EEF7-3568-E4B3-6288
    constexpr explicit EqQuality(double factor) noexcept : factor_(factor) {}

    /// The factor.
    // uses-cert: stamp GOLD 4460-3223-18BB-5519
    [[nodiscard]] constexpr double factor() const noexcept { return factor_; }

private:
    double factor_;
};

/// Gain of a peaking filter at its centre, negative for a cut.
// uses-cert: stamp GOLD 33CA-92CB-71B3-2722
class EqBoost {
public:
    /// The gain in dB.
    // uses-cert: stamp GOLD E639-A34B-2365-5852
    constexpr explicit EqBoost(double decibels) noexcept
        : decibels_(decibels) {}

    /// dB.
    // uses-cert: stamp GOLD D47A-F003-B5C7-1396
    [[nodiscard]] constexpr double decibels() const noexcept
    {
        return decibels_;
    }

private:
    double decibels_;
};

/// Level of an enhancement, 0 (off) to 100 (as compiled).
// uses-cert: stamp GOLD B15E-E2EC-D515-B1F4
class DefaultLevel {
public:
    /// The level in percent.
    // uses-cert: stamp GOLD 355C-CE3E-9CFC-BAB4
    constexpr explicit DefaultLevel(int percent) noexcept
        : percent_(percent) {}

    /// Percent.
    // uses-cert: stamp GOLD 3268-14E6-E8FF-8A68
    [[nodiscard]] constexpr int percent() const noexcept { return percent_; }

private:
    int percent_;
};

/// The high pass stage of the equalizer.
// uses-cert: stamp GOLD C5BF-6CA8-2B32-C51A
struct EqDefaultHighPass {
    /// Corner frequency.
    EqCentre centre;
    /// Quality factor.
    EqQuality quality;
};

/// One peaking stage of the equalizer.
// uses-cert: stamp GOLD AEE7-5305-6399-37ED
struct EqDefaultPeak {
    /// Centre frequency.
    EqCentre centre;
    /// Quality factor.
    EqQuality quality;
    /// Gain at the centre.
    EqBoost boost;
};

}  // namespace dsp
