// uses-cert: stamp-file GOLD 703A-4FA9-AFB0-4A4D
/// @file
/// Types of the sound of the DSP program as downloaded. Local to dsp_core,
/// to be moved to the common typed units of core once they exist.
#pragma once

namespace dsp {

/// Centre or corner frequency of a filter.
// uses-cert: stamp GOLD B83B-6A79-F4EB-997D
class EqCentre {
public:
    /// The frequency in Hz.
    // uses-cert: stamp GOLD C1B4-A1EA-2037-B18A
    constexpr explicit EqCentre(double hertz) noexcept : hertz_(hertz) {}

    /// Hz.
    // uses-cert: stamp GOLD 0A21-5D3E-044E-782D
    [[nodiscard]] constexpr double hertz() const noexcept { return hertz_; }

private:
    double hertz_;
};

/// Quality factor of a filter.
// uses-cert: stamp GOLD 05A2-1BAD-0491-E4FE
class EqQuality {
public:
    /// A pure number.
    // uses-cert: stamp GOLD 6CEB-A402-94F8-874A
    constexpr explicit EqQuality(double factor) noexcept : factor_(factor) {}

    /// The factor.
    // uses-cert: stamp GOLD B720-4875-4642-8BF5
    [[nodiscard]] constexpr double factor() const noexcept { return factor_; }

private:
    double factor_;
};

/// Gain of a peaking filter at its centre, negative for a cut.
// uses-cert: stamp GOLD 951B-5D1D-4F49-6A21
class EqBoost {
public:
    /// The gain in dB.
    // uses-cert: stamp GOLD 7400-C395-5180-D6CE
    constexpr explicit EqBoost(double decibels) noexcept
        : decibels_(decibels) {}

    /// dB.
    // uses-cert: stamp GOLD 7EA2-D222-8631-A684
    [[nodiscard]] constexpr double decibels() const noexcept
    {
        return decibels_;
    }

private:
    double decibels_;
};

/// Level of an enhancement, 0 (off) to 100 (as compiled).
// uses-cert: stamp GOLD C97D-D4F6-634D-3F8C
class DefaultLevel {
public:
    /// The level in percent.
    // uses-cert: stamp GOLD 57A7-2087-9DDA-B7D2
    constexpr explicit DefaultLevel(int percent) noexcept
        : percent_(percent) {}

    /// Percent.
    // uses-cert: stamp GOLD F7DE-1022-0B4A-29B6
    [[nodiscard]] constexpr int percent() const noexcept { return percent_; }

private:
    int percent_;
};

/// The high pass stage of the equalizer.
// uses-cert: stamp GOLD 8487-9EC1-FEC9-215B
struct EqDefaultHighPass {
    /// Corner frequency.
    EqCentre centre;
    /// Quality factor.
    EqQuality quality;
};

/// One peaking stage of the equalizer.
// uses-cert: stamp GOLD 66F0-5596-6439-0BE9
struct EqDefaultPeak {
    /// Centre frequency.
    EqCentre centre;
    /// Quality factor.
    EqQuality quality;
    /// Gain at the centre.
    EqBoost boost;
};

}  // namespace dsp
