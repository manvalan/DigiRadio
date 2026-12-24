// uses-cert: stamp-file GOLD F2C6-12A3-A331-045D
/// @file
/// The saved-station routes over the station list.
#include "station_routes.hpp"

namespace firmware {

/// The recaller stands on the memory and the profile built before it.
// uses-cert: stamp GOLD C39A-85E2-668C-1EE8
StationRecallSide::StationRecallSide(const StationPorts& ports,
                                     const api::ICommandGate& gate,
                                     const api::ListenPorts& listen) noexcept
    : clock(ports.clock),
      last(ports.choice, clock),
      recaller(ports.tuner, profile, last),
      tune(ports.list, recaller, gate, listen)
{
}

/// Every route reads and writes the same list; the reset takes its own port.
// uses-cert: stamp GOLD C030-F0FB-95BA-DAA7
StationRoutes::StationRoutes(const StationPorts& ports,
                             const api::ICommandGate& gate,
                             const api::ListenPorts& listen) noexcept
    : list(ports.list, gate),
      remove(ports.list, gate),
      reorder(ports.list, gate),
      reset(ports.reset, gate),
      recall(ports, gate, listen)
{
}

}  // namespace firmware
