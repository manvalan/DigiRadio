// uses-cert: stamp-file GOLD DE82-1282-C44C-03D8
/// @file
/// The commands other tasks may give to the DSP task.
#pragma once

#include <variant>

#include "dsp/audio_controls.hpp"
#include "dsp/path_command.hpp"
#include "dsp/sound_command.hpp"
#include "dsp/sound_settings.hpp"

namespace dsp {

/// Ramp the master volume to this level.
// uses-cert: stamp GOLD 7350-C901-7302-48F6
struct SetVolumeDb {
    /// Target in dB; see AudioControls::setVolume.
    double db;
};

/// Mute the source.
// uses-cert: stamp GOLD F172-41DA-5221-7204
struct Mute {};

/// Let the source through again.
// uses-cert: stamp GOLD 59BF-D62E-4F99-AC57
struct Unmute {};

/// Set the source selector. It does not mute: the caller mutes around it.
// uses-cert: stamp GOLD FAB9-4255-6FE1-77C2
struct SetSourceIndex {
    /// Input to route.
    SourceIndex source;
};

/// Change a group of the settings of the sound.
// uses-cert: stamp GOLD 5F3A-0B94-EB28-12C9
struct ChangeFeature {
    /// The group and its new values.
    FeatureChange change;
};

/// Make one input sound its own way. It is one command, so that it is
/// waited for once: the bands, then the trim, the loudness and the bass
/// enhancer; the first failure ends it and leaves what was written.
// uses-cert: stamp GOLD BA23-BA86-893C-8B10
struct ApplySourceSound {
    /// Every band that may be changed.
    EqBands eq;
    /// Level of the input.
    SetSourceTrim trim;
    /// Loudness.
    SetLoudness loudness;
    /// Bass enhancer.
    SetBassEnhancer bass;
};

/// Silence the program, download it again and forget what it was told.
// uses-cert: stamp GOLD EA32-D8C1-DFB2-2C22
struct ReloadProgram {};

/// One command for the DSP task.
using AudioCommand = std::variant<SetVolumeDb, Mute, Unmute, SetSourceIndex,
                                  SoundCommand, PathCommand,
                                  ChangeFeature, ApplySourceSound,
                                  ReloadProgram>;

}  // namespace dsp
