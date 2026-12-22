// uses-cert: stamp-file GOLD F847-5116-0844-A760
/// @file
/// Collects the readings of one station.
#pragma once

#include "radio/crystal_math.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/radio_desk.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// Tunes a station, lets it settle and reads it kOffsetSamples times.
// uses-cert: stamp GOLD 9CB8-A524-61B3-E943
class OffsetSampler {
public:
    /// Both must outlive the sampler.
    OffsetSampler(RadioDesk& desk, IDelay& delay) noexcept;

    /// The error of the station. BootFailed or TuneFailed when it cannot
    /// be tuned, otherwise as estimateOffset.
    [[nodiscard]] OffsetResult sample(const FmFrequency& station);

private:
    RadioDesk& desk_;
    IDelay& delay_;
};

}  // namespace radio
