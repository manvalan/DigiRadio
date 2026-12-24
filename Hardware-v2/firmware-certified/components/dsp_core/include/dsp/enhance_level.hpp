// uses-cert: stamp-file GOLD 4B78-DD56-EAA3-1616
/// @file
/// Ranged levels of the enhancements. Local to dsp_core, to be moved to the
/// common typed units of core once they exist.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// Depth of an enhancement: 0 takes it out, 100 is the program as compiled.
// uses-cert: stamp GOLD 7669-BE66-173C-AD3F
class EnhanceLevel {
public:
    /// A percentage from 0 to 100; else DspError::BadArgument.
    [[nodiscard]] static std::expected<EnhanceLevel, DspError> make(
        int percent);

    /// Percent.
    // uses-cert: stamp GOLD 3063-7488-673F-F146
    [[nodiscard]] int percent() const noexcept { return percent_; }

    /// Same level or not.
    bool operator==(const EnhanceLevel&) const = default;

private:
    // uses-cert: stamp GOLD 9246-5189-4C18-805A
    explicit EnhanceLevel(int percent) noexcept : percent_(percent) {}

    int percent_;
};

/// Intensity of the bass enhancer relative to the compiled one: 100 is as
/// compiled, 200 twice as strong.
// uses-cert: stamp GOLD 09E2-5906-A6F5-36C0
class BassIntensity {
public:
    /// A percentage from 0 to 200; else DspError::BadArgument.
    [[nodiscard]] static std::expected<BassIntensity, DspError> make(
        int percent);

    /// Percent.
    // uses-cert: stamp GOLD EE6D-94D3-FD9F-3151
    [[nodiscard]] int percent() const noexcept { return percent_; }

private:
    // uses-cert: stamp GOLD ABAD-24DF-C0F3-58E5
    explicit BassIntensity(int percent) noexcept : percent_(percent) {}

    int percent_;
};

}  // namespace dsp
