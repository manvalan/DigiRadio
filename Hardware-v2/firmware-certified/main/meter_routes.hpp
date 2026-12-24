// uses-cert: stamp-file GOLD EC07-DA8B-0CA4-6DBB
/// @file
/// The routes that read the meters of the DSP, and the mixer beside them.
#pragma once

#include "api/command_gate.hpp"
#include "api/meter_endpoints.hpp"
#include "api/mixer_endpoint.hpp"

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

/// The routes of the sound of the DSP: its meters and its mixer.
// uses-cert: stamp GOLD DFEB-C0AD-F121-06D8
struct SoundRoutes {
    /// Builds the routes over the ports and the command gate.
    SoundRoutes(const api::MixerPorts& ports,
                const api::ICommandGate& gate) noexcept;

    /// The levels and the VU.
    MeterRoutes meters;
    /// GET and PUT /api/audio/mixer.
    api::MixerEndpoint mixer;
};

}  // namespace firmware
