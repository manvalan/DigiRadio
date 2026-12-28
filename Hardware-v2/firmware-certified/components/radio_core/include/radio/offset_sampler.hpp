// uses-cert: stamp-file GOLD 09AF-6F5E-9867-A1C9
/// @file
/// Collects the readings of one station.
#pragma once

#include "radio/crystal_math.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/radio_desk.hpp"
#include "radio/station_turns.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// Tunes a station, lets it settle and reads it kOffsetSamples times, all
/// in one call: the turns of StationTurns one after the other.
// uses-cert: stamp GOLD BBC3-706E-C80C-F5E8
class OffsetSampler {
public:
    /// Both must outlive the sampler.
    OffsetSampler(RadioDesk& desk, IDelay& delay) noexcept;

    /// The error of the station. BootFailed or TuneFailed when it cannot
    /// be tuned, otherwise as estimateOffset.
    [[nodiscard]] OffsetResult sample(const FmFrequency& station);

private:
    StationTurns turns_;
};

}  // namespace radio
