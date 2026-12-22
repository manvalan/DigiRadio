// uses-cert: stamp-file GOLD 4316-DADD-2777-ABBD
/// @file
/// Ranged levels of the enhancements. Local to dsp_core, to be moved to the
/// common typed units of core once they exist.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// Depth of an enhancement: 0 takes it out, 100 is the program as compiled.
// uses-cert: stamp GOLD 402B-CA20-71D2-9663
class EnhanceLevel {
public:
    /// A percentage from 0 to 100; else DspError::BadArgument.
    [[nodiscard]] static std::expected<EnhanceLevel, DspError> make(
        int percent);

    /// Percent.
    // uses-cert: stamp GOLD 107A-D054-C31C-6291
    [[nodiscard]] int percent() const noexcept { return percent_; }

    /// Same level or not.
    bool operator==(const EnhanceLevel&) const = default;

private:
    // uses-cert: stamp GOLD 5670-8716-28CE-24E5
    explicit EnhanceLevel(int percent) noexcept : percent_(percent) {}

    int percent_;
};

/// Intensity of the bass enhancer relative to the compiled one: 100 is as
/// compiled, 200 twice as strong.
// uses-cert: stamp GOLD 8D4A-712A-DE38-61BD
class BassIntensity {
public:
    /// A percentage from 0 to 200; else DspError::BadArgument.
    [[nodiscard]] static std::expected<BassIntensity, DspError> make(
        int percent);

    /// Percent.
    // uses-cert: stamp GOLD A367-6B5C-94F2-3091
    [[nodiscard]] int percent() const noexcept { return percent_; }

private:
    // uses-cert: stamp GOLD 82AB-FC6C-E182-0426
    explicit BassIntensity(int percent) noexcept : percent_(percent) {}

    int percent_;
};

}  // namespace dsp
