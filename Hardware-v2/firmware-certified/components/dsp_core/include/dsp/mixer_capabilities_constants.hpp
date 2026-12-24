// uses-cert: stamp-file GOLD 3EF9-D090-777E-5F59
/// @file
/// What DSP program v5.1 lets the mixer do, one line per strip. Values only:
/// no function lives here.
#pragma once

#include "core/unit_ranges.hpp"
#include "core/profile_ranges.hpp"
#include "dsp/mixer_types.hpp"

namespace dsp {

/// An input: its trim cell, and the source mute while it is listened.
constexpr StripCapability kInputStripV51{LevelKind::Variable,
    MuteKind::Ramped,
    {core::TrimGainRange::kMin, core::TrimGainRange::kMax}};

/// The Bluetooth speaker: the master volume and the output mute.
constexpr StripCapability kSpeakerStripV51{LevelKind::Variable,
    MuteKind::Ramped,
    {core::VolumeRange::kMin, core::VolumeRange::kMax}};

/// TOSLINK or ESP32: no cell sets their level or mutes them.
constexpr StripCapability kLineStripV51{LevelKind::Fixed,
    MuteKind::Unavailable, {kFixedOutputLevel, kFixedOutputLevel}};

/// Program v5.1.
constexpr MixerCapabilities kProgramV51Mixer{
    {kInputStripV51, kInputStripV51, kInputStripV51},
    {kSpeakerStripV51, kLineStripV51, kLineStripV51},
    SumKind::OneAtATime};

}  // namespace dsp
