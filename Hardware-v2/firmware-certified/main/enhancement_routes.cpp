// uses-cert: stamp-file GOLD 51FB-A200-E8AB-4C32
/// @file
/// The enhancement routes of the API, over the port of the DSP.
#include "enhancement_routes.hpp"

namespace firmware {

/// Both go through the command gate of the HTTP channel.
// uses-cert: stamp GOLD C566-3BC0-162A-20D2
EnhanceRoutes::EnhanceRoutes(api::IEnhancementControl& port,
                             const api::ICommandGate& gate) noexcept
    : stereo(port, gate, api::EnhanceKind::Stereo),
      bass(port, gate, api::EnhanceKind::Bass)
{
}

}  // namespace firmware
