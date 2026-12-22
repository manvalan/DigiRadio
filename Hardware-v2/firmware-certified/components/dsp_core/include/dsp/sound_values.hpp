// uses-cert: stamp-file GOLD F0F9-CFA5-4ADC-3291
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
// uses-cert: stamp GOLD 126C-0E31-8F5E-431E
class Balance {
public:
    /// From -1 to +1; else, and for NaN, DspError::BadArgument.
    [[nodiscard]] static std::expected<Balance, DspError> make(double side);

    /// The balance.
    // uses-cert: stamp GOLD 05E7-152B-5FC4-2951
    [[nodiscard]] double side() const noexcept { return side_; }

private:
    // uses-cert: stamp GOLD F895-C4DD-79B6-48C3
    explicit Balance(double side) noexcept : side_(side) {}

    double side_;
};

/// Width of the stereo image: 0 mono, 1 as recorded, up to 1.5.
// uses-cert: stamp GOLD 2127-DD85-BE50-B156
class StereoWidth {
public:
    /// From 0 to 1.5; else, and for NaN, DspError::BadArgument.
    [[nodiscard]] static std::expected<StereoWidth, DspError> make(
        double factor);

    /// The factor.
    // uses-cert: stamp GOLD 1331-40C3-7621-98D1
    [[nodiscard]] double factor() const noexcept { return factor_; }

private:
    // uses-cert: stamp GOLD 968B-5551-B6E5-EE30
    explicit StereoWidth(double factor) noexcept : factor_(factor) {}

    double factor_;
};

/// Level trim of one input.
// uses-cert: stamp GOLD CEAC-6769-690F-4845
class TrimGain {
public:
    /// From -24 to +12 dB; else, and for NaN, DspError::BadArgument.
    [[nodiscard]] static std::expected<TrimGain, DspError> make(
        double decibels);

    /// dB.
    // uses-cert: stamp GOLD 04D1-4462-E112-17A1
    [[nodiscard]] double decibels() const noexcept { return decibels_; }

private:
    // uses-cert: stamp GOLD AF11-7C0F-FAA6-7570
    explicit TrimGain(double decibels) noexcept : decibels_(decibels) {}

    double decibels_;
};

/// How far the programme goes down under the beep.
// uses-cert: stamp GOLD 3D47-6A2C-965B-872F
class DuckDepth {
public:
    /// From -40 to 0 dB; else, and for NaN, DspError::BadArgument.
    [[nodiscard]] static std::expected<DuckDepth, DspError> make(
        double decibels);

    /// dB.
    // uses-cert: stamp GOLD 1E38-0761-F7DC-8507
    [[nodiscard]] double decibels() const noexcept { return decibels_; }

private:
    // uses-cert: stamp GOLD 826A-D121-6C73-24A1
    explicit DuckDepth(double decibels) noexcept : decibels_(decibels) {}

    double decibels_;
};

/// Delay of the TOSLINK output.
// uses-cert: stamp GOLD 633C-C68A-BD11-481F
class ToslinkDelay {
public:
    /// From 0 to 150 ms; else DspError::BadArgument.
    [[nodiscard]] static std::expected<ToslinkDelay, DspError> make(
        std::chrono::milliseconds time);

    /// The delay in samples of the 48 kHz program.
    [[nodiscard]] std::int32_t samples() const noexcept;

private:
    // uses-cert: stamp GOLD 97CB-128E-F92D-8528
    explicit ToslinkDelay(std::chrono::milliseconds time) noexcept
        : time_(time) {}

    std::chrono::milliseconds time_;
};

}  // namespace dsp
