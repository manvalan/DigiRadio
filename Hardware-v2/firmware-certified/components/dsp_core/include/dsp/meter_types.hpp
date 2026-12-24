// uses-cert: stamp-file GOLD 7CC2-BC4D-2BA4-4719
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
// uses-cert: stamp GOLD 5481-3EDF-2157-E325
struct PhaseSpread {
    /// Time between two reads.
    core::Delay<core::us> step;
    /// Number of reads.
    MeterReads reads;
};

/// The two channels of one meter.
// uses-cert: stamp GOLD E69A-92B8-E16C-5472
struct StereoMeter {
    /// Left channel.
    MeterId left;
    /// Right channel.
    MeterId right;
};

/// The measured levels of a stereo meter.
// uses-cert: stamp GOLD FB91-3CEB-55DC-993D
struct StereoLevel {
    /// Left channel.
    core::Level<core::ddBFS> left;
    /// Right channel.
    core::Level<core::ddBFS> right;

    /// Same levels.
    bool operator==(const StereoLevel&) const = default;
};

}  // namespace dsp
