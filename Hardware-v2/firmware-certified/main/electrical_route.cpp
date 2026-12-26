// uses-cert: stamp-file GOLD FDF6-9025-6E07-2A8C
/// @file
/// Construction of the electrical route.
#include "electrical_route.hpp"

namespace firmware {

// uses-cert: stamp GOLD 12C5-B557-88AE-16A2
ElectricalRoute::ElectricalRoute(const power::LoadViews& views,
                                 power::PowerStatusCell& status,
                                 const api::ICommandGate& gate) noexcept
    : loads(views),
      sampler(history, views.clock, loads),
      observer(status, sampler),
      endpoint(api::ElectricalPorts{status, history, loads, gate})
{
}

}  // namespace firmware
