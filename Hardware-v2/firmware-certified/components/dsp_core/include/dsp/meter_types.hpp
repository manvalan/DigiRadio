// uses-cert: stamp-file GOLD 2948-54E6-6812-EEF1
/// @file
/// What a measure of the meters is asked with and what it gives.
#pragma once

#include "core/bounded.hpp"
#include "core/quantity.hpp"
#include "dsp/meter_constants.hpp"
#include "dsp/meter_id.hpp"

namespace dsp {

/// How many times a meter is read for one measure.
using MeterReads = core::Bounded<std::uint8_t, MeterReadsRange>;

/// Reads spaced in time, so that they cover one period of a tone: a meter
/// holds an instant value, the phase of the wave.
// uses-cert: stamp GOLD 5D2A-3FAF-4985-766A
struct PhaseSpread {
    /// Time between two reads.
    core::Delay<core::us> step;
    /// Number of reads.
    MeterReads reads;
};

/// The two channels of one meter.
// uses-cert: stamp GOLD 4705-8306-4D49-0AFC
struct StereoMeter {
    /// Left channel.
    MeterId left;
    /// Right channel.
    MeterId right;
};

/// The measured levels of a stereo meter.
// uses-cert: stamp GOLD 638F-B0DF-4A94-F858
struct StereoLevel {
    /// Left channel.
    core::Level<core::ddBFS> left;
    /// Right channel.
    core::Level<core::ddBFS> right;

    /// Same levels.
    bool operator==(const StereoLevel&) const = default;
};

}  // namespace dsp
