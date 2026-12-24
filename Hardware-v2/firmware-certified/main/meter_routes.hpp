// uses-cert: stamp-file GOLD DD92-03F6-1CC2-43CA
/// @file
/// The routes that read the meters of the DSP.
#pragma once

#include "api/command_gate.hpp"
#include "api/meter_endpoints.hpp"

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

}  // namespace firmware
