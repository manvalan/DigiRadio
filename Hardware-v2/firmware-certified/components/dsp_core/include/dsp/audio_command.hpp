// uses-cert: stamp-file GOLD 8834-5A0B-B45A-B717
/// @file
/// The commands other tasks may give to the DSP task.
#pragma once

#include <variant>

#include "dsp/audio_controls.hpp"
#include "dsp/mix_command.hpp"
#include "dsp/path_command.hpp"
#include "dsp/sound_command.hpp"
#include "dsp/sound_settings.hpp"

namespace dsp {

/// Ramp the master volume to this level.
// uses-cert: stamp GOLD 3B17-8B70-F953-93B4
struct SetVolumeDb {
    /// Target in dB; see AudioControls::setVolume.
    double db;
};

/// Mute the source.
// uses-cert: stamp GOLD 760E-FE7C-06F9-69B2
struct Mute {};

/// Let the source through again.
// uses-cert: stamp GOLD 5953-872B-B8D5-7269
struct Unmute {};

/// Set the source selector. It does not mute: the caller mutes around it.
// uses-cert: stamp GOLD BE01-1696-12D0-CACD
struct SetSourceIndex {
    /// Input to route.
    SourceIndex source;
};

/// Change a group of the settings of the sound.
// uses-cert: stamp GOLD A9BB-0C2B-62AB-54C4
struct ChangeFeature {
    /// The group and its new values.
    FeatureChange change;
};

/// Make one input sound its own way. It is one command, so that it is
/// waited for once: the bands, then the trim and the loudness;
/// the first failure ends it and leaves what was written.
// uses-cert: stamp GOLD 7360-3F60-98C7-5E8F
struct ApplySourceSound {
    /// Every band that may be changed.
    EqBands eq;
    /// Level of the input.
    SetSourceTrim trim;
    /// Loudness.
    SetLoudness loudness;
};

/// One command for the DSP task.
using AudioCommand = std::variant<SetVolumeDb, Mute, Unmute, SetSourceIndex,
                                  SoundCommand, PathCommand,
                                  ChangeFeature, ApplySourceSound,
                                  mixer::MixCommand>;

}  // namespace dsp
