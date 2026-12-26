// uses-cert: stamp-file GOLD 0B00-CB05-6137-B870
/// @file
/// Ranged values of the image and path commands. Local to dsp_core, to be
/// moved to the common typed units of core once they exist.
#pragma once

#include <chrono>
#include <cstdint>
#include <expected>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// Balance: -1 all left, 0 centred, +1 all right.
// uses-cert: stamp GOLD DBAF-2EC2-646F-F0F6
class Balance {
public:
    /// From -1 to +1; else, and for NaN, DspError::BadArgument.
    [[nodiscard]] static std::expected<Balance, DspError> make(double side);

    /// The balance.
    // uses-cert: stamp GOLD 7113-9470-D5AA-D836
    [[nodiscard]] double side() const noexcept { return side_; }

private:
    // uses-cert: stamp GOLD FFC6-D805-F44F-EF4B
    explicit Balance(double side) noexcept : side_(side) {}

    double side_;
};

/// Width of the stereo image: 0 mono, 1 as recorded, up to 1.5.
// uses-cert: stamp GOLD 6F42-3FAC-4AFE-07C1
class StereoWidth {
public:
    /// From 0 to 1.5; else, and for NaN, DspError::BadArgument.
    [[nodiscard]] static std::expected<StereoWidth, DspError> make(
        double factor);

    /// The factor.
    // uses-cert: stamp GOLD 05B2-6EDA-8EDD-AAEE
    [[nodiscard]] double factor() const noexcept { return factor_; }

private:
    // uses-cert: stamp GOLD C5D2-6D99-2A4A-A6FF
    explicit StereoWidth(double factor) noexcept : factor_(factor) {}

    double factor_;
};

/// Level trim of one input.
// uses-cert: stamp GOLD 827A-D99C-0FCD-2F85
class TrimGain {
public:
    /// From -24 to +12 dB; else, and for NaN, DspError::BadArgument.
    [[nodiscard]] static std::expected<TrimGain, DspError> make(
        double decibels);

    /// dB.
    // uses-cert: stamp GOLD E56E-53E9-0324-0869
    [[nodiscard]] double decibels() const noexcept { return decibels_; }

private:
    // uses-cert: stamp GOLD 24BE-3676-3057-3235
    explicit TrimGain(double decibels) noexcept : decibels_(decibels) {}

    double decibels_;
};

/// How far the programme goes down under the beep.
// uses-cert: stamp GOLD 46DB-4039-505A-BF21
class DuckDepth {
public:
    /// From -40 to 0 dB; else, and for NaN, DspError::BadArgument.
    [[nodiscard]] static std::expected<DuckDepth, DspError> make(
        double decibels);

    /// dB.
    // uses-cert: stamp GOLD 2670-EC30-7B7E-800A
    [[nodiscard]] double decibels() const noexcept { return decibels_; }

private:
    // uses-cert: stamp GOLD BA5B-7B94-99E0-165D
    explicit DuckDepth(double decibels) noexcept : decibels_(decibels) {}

    double decibels_;
};

/// Delay of the TOSLINK output.
// uses-cert: stamp GOLD AD37-BEEE-D11A-7C2C
class ToslinkDelay {
public:
    /// From 0 to 150 ms; else DspError::BadArgument.
    [[nodiscard]] static std::expected<ToslinkDelay, DspError> make(
        std::chrono::milliseconds time);

    /// The delay in samples of the 48 kHz program.
    [[nodiscard]] std::int32_t samples() const noexcept;

    /// The delay as a time.
    // uses-cert: stamp GOLD 8245-594E-327B-1C29
    [[nodiscard]] std::chrono::milliseconds time() const noexcept
    {
        return time_;
    }

private:
    // uses-cert: stamp GOLD 70B3-30F1-B6C6-A54F
    explicit ToslinkDelay(std::chrono::milliseconds time) noexcept
        : time_(time) {}

    std::chrono::milliseconds time_;
};

}  // namespace dsp
