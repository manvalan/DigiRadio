// uses-cert: stamp-file GOLD 8C8B-2CE8-13C8-C6A2
/// @file
/// Validated band and stage of the parametric EQ.
#pragma once

#include <cstddef>
#include <expected>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// A peaking band inside the limits of eq_constants.hpp.
// uses-cert: stamp GOLD 0519-4867-60AE-C775
class EqBandSetting {
public:
    /// Checks the band: centre within kEqMinHz..kEqMaxHz and below half the
    /// sample rate, q and gain within their limits. Anything else, NaN and
    /// infinity included, is DspError::BadArgument.
    [[nodiscard]] static std::expected<EqBandSetting, DspError> make(
        double centerHz, double q, double gainDb);

    /// Two bands with the same centre, q and gain.
    [[nodiscard]] bool operator==(const EqBandSetting&) const = default;

    /// Centre frequency.
    // uses-cert: stamp GOLD 8727-605F-4CD1-6595
    [[nodiscard]] double centerHz() const noexcept { return centerHz_; }

    /// Quality factor.
    // uses-cert: stamp GOLD D2D5-765D-0043-4759
    [[nodiscard]] double q() const noexcept { return q_; }

    /// Gain at the centre.
    // uses-cert: stamp GOLD 8E4F-A22E-A31A-B1D1
    [[nodiscard]] double gainDb() const noexcept { return gainDb_; }

private:
    // uses-cert: stamp GOLD 0918-720B-40EF-D9BE
    EqBandSetting(double centerHz, double q, double gainDb) noexcept
        : centerHz_(centerHz), q_(q), gainDb_(gainDb) {}

    double centerHz_;
    double q_;
    double gainDb_;
};

/// One of the biquad stages of the EQ block.
// uses-cert: stamp GOLD DBF8-CAEF-8EBE-A3F9
class EqStage {
public:
    /// The stage with this index, from 0; DspError::BadArgument beyond the
    /// last one.
    [[nodiscard]] static std::expected<EqStage, DspError> make(
        std::size_t index);

    /// Position in the EQ block.
    // uses-cert: stamp GOLD A589-F60A-C1FA-78CA
    [[nodiscard]] std::size_t index() const noexcept { return index_; }

    /// True for the stage whose filter may not be changed.
    [[nodiscard]] bool locked() const noexcept;

private:
    // uses-cert: stamp GOLD C5F8-EDF0-C8B9-D5CE
    explicit EqStage(std::size_t index) noexcept : index_(index) {}

    std::size_t index_;
};

}  // namespace dsp
