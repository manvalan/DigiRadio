// uses-cert: stamp-file GOLD 75B0-9F97-DD74-B495
/// @file
/// The commands other tasks may give to the DSP task.
#pragma once

#include <variant>

#include "dsp/audio_controls.hpp"
#include "dsp/path_command.hpp"
#include "dsp/sound_command.hpp"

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

/// One command for the DSP task.
using AudioCommand = std::variant<SetVolumeDb, Mute, Unmute, SetSourceIndex,
    SoundCommand, PathCommand>;

}  // namespace dsp
