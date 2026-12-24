// uses-cert: stamp-file GOLD ABD2-F22D-1995-B703
/// @file
/// The saved-station routes over the station list.
#include "station_routes.hpp"

namespace firmware {

/// The recaller stands on the memory and the profile built before it.
// uses-cert: stamp GOLD DBF6-072B-D9FB-779A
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
// uses-cert: stamp GOLD AA05-8124-0C75-CB43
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
