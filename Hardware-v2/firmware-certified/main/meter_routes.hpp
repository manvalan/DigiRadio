// uses-cert: stamp-file GOLD 3DAD-9B6F-5B93-A59B
/// @file
/// The routes that read the meters of the DSP, and the mixer beside them.
#pragma once

#include "api/command_gate.hpp"
#include "api/meter_endpoints.hpp"
#include "api/sound_v6_endpoints.hpp"

namespace firmware {

/// The reads of the meters.
// uses-cert: stamp GOLD F6BA-E772-0D70-661C
struct MeterRoutes {
    /// Builds the routes over the port and the command gate.
    MeterRoutes(const api::ILevelMeters& port,
                const api::ICommandGate& gate) noexcept;

    /// GET /api/audio/levels.
    api::LevelsEndpoint levels;
    /// GET /api/dsp/vu.
    api::VuEndpoint vu;
};

/// What the routes of mixer, equalizer and outputs reach.
// uses-cert: stamp GOLD BD75-FC14-8882-CCCC
struct SoundPortsV6 {
    /// The mixer and its scenes.
    api::IMixerScenes& mixer;
    /// The equalizer and its presets.
    api::IEqualizer& equalizer;
    /// What each output has of its own.
    api::IOutputs& outputs;
    /// The meters of the DSP.
    const api::ILevelMeters& meters;
};

/// The routes of the sound of the DSP: meters, mixer, equalizer, outputs.
// uses-cert: stamp GOLD 62D8-CAF0-12E5-64F7
struct SoundRoutes {
    /// Builds the routes over the ports and the command gate.
    SoundRoutes(const SoundPortsV6& ports,
                const api::ICommandGate& gate) noexcept;

    /// The levels and the VU.
    MeterRoutes meters;
    /// GET and PUT /api/audio/mixer.
    api::SceneMixerEndpoint mixer;
    /// /api/audio/mixer/scenes.
    api::SceneShelfEndpoint scenes;
    /// /api/audio/eq.
    api::EqualizerEndpoint equalizer;
    /// /api/audio/output/bt_speaker.
    api::OutputEndpoint speaker;
    /// /api/audio/output/toslink.
    api::OutputEndpoint toslink;
    /// /api/audio/output/esp32.
    api::OutputEndpoint esp32;
};

}  // namespace firmware
