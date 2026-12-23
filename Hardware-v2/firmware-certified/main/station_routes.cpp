// uses-cert: stamp-file GOLD BDDC-269E-B044-20FE
/// @file
/// The saved-station routes over the station list.
#include "station_routes.hpp"

namespace firmware {

/// The recaller stands on the memory and the profile built before it.
// uses-cert: stamp GOLD 85AD-140B-5B38-1847
StationRecallSide::StationRecallSide(const StationPorts& ports,
                                     const api::ICommandGate& gate) noexcept
    : clock(ports.clock),
      last(ports.choice, clock),
      recaller(ports.tuner, profile, last),
      tune(ports.list, recaller, gate)
{
}

/// Every route reads and writes the same list; the reset takes its own port.
// uses-cert: stamp GOLD DCF6-5D73-EC2C-BBE0
StationRoutes::StationRoutes(const StationPorts& ports,
                             const api::ICommandGate& gate) noexcept
    : list(ports.list, gate),
      remove(ports.list, gate),
      reorder(ports.list, gate),
      reset(ports.reset, gate),
      recall(ports, gate)
{
}

}  // namespace firmware
