// uses-cert: stamp-file GOLD 919C-CED6-9318-35B2
/// @file
/// Collects the readings of one station.
#pragma once

#include "radio/crystal_math.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/radio_desk.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// Tunes a station, lets it settle and reads it kOffsetSamples times.
// uses-cert: stamp GOLD 0063-DFF2-2833-922E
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
