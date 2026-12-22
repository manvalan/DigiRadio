// uses-cert: stamp-file GOLD 156E-B68A-A67E-0CD5
/// @file
/// A measure asked to the DSP task, and its answer.
#pragma once

#include <expected>

#include "core/quantity.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/meter_types.hpp"
#include "dsp/request_slot.hpp"

namespace dsp {

/// Measure one stereo meter.
// uses-cert: stamp GOLD 3962-54F7-088C-FD17
struct ProbeRequest {
    /// The two channels.
    StereoMeter meter;
    /// How each one is read.
    PhaseSpread spread;
    /// Time the DSP task waits before it reads, so that the caller can
    /// meanwhile play a sound.
    core::Delay<core::ms> after;
};

/// The levels, or why the chip gave none.
using ProbeAnswer = std::expected<StereoLevel, DspError>;

/// Room for one measure between a caller and the DSP task.
using ProbeSlot = RequestSlot<ProbeRequest, ProbeAnswer>;

}  // namespace dsp
