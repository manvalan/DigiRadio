// uses-cert: stamp-file GOLD 0E0D-32B5-B199-8ADE
/// @file
/// Validated band and stage of the parametric EQ.
#pragma once

#include <cstddef>
#include <expected>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// A peaking band inside the limits of eq_constants.hpp.
// uses-cert: stamp GOLD B61D-EE69-EFAC-54BD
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
    // uses-cert: stamp GOLD 0A21-BE2C-DEB7-0AA5
    [[nodiscard]] double centerHz() const noexcept { return centerHz_; }

    /// Quality factor.
    // uses-cert: stamp GOLD FCD1-B715-9EC2-D66C
    [[nodiscard]] double q() const noexcept { return q_; }

    /// Gain at the centre.
    // uses-cert: stamp GOLD 7DB8-AE3D-A3A4-7D58
    [[nodiscard]] double gainDb() const noexcept { return gainDb_; }

private:
    // uses-cert: stamp GOLD C49C-85F6-AA49-3951
    EqBandSetting(double centerHz, double q, double gainDb) noexcept
        : centerHz_(centerHz), q_(q), gainDb_(gainDb) {}

    double centerHz_;
    double q_;
    double gainDb_;
};

/// One of the biquad stages of the EQ block.
// uses-cert: stamp GOLD E591-1332-0175-3893
class EqStage {
public:
    /// The stage with this index, from 0; DspError::BadArgument beyond the
    /// last one.
    [[nodiscard]] static std::expected<EqStage, DspError> make(
        std::size_t index);

    /// Position in the EQ block.
    // uses-cert: stamp GOLD F99A-806A-15E5-31D3
    [[nodiscard]] std::size_t index() const noexcept { return index_; }

    /// True for the stage whose filter may not be changed.
    [[nodiscard]] bool locked() const noexcept;

private:
    // uses-cert: stamp GOLD C6C4-531A-4560-5F90
    explicit EqStage(std::size_t index) noexcept : index_(index) {}

    std::size_t index_;
};

}  // namespace dsp
