// uses-cert: stamp-file GOLD 8C67-C3EF-DC5A-2592
/// @file
/// The enhancement routes of the API, over the port of the DSP.
#pragma once

#include "api/command_gate.hpp"
#include "api/enhancement_control.hpp"
#include "api/enhancement_endpoints.hpp"

namespace firmware {

/// POST /api/audio/stereo-enhance and bass-enhance, which the app calls
/// after each profile. The test tone and the factory reset are not here.
// uses-cert: stamp GOLD 14E5-DA7F-FCA2-D106
struct EnhanceRoutes {
    /// Builds both over the port and the command gate, which must outlive
    /// them.
    EnhanceRoutes(api::IEnhancementControl& port,
                  const api::ICommandGate& gate) noexcept;

    /// POST the level of the stereo effect.
    api::EnhanceEndpoint stereo;
    /// POST the level of the bass effect.
    api::EnhanceEndpoint bass;
};

}  // namespace firmware
