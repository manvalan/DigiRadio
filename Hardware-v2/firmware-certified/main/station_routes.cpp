// uses-cert: stamp-file GOLD 7556-0C0F-AE5D-F469
/// @file
/// The saved-station routes over the station list.
#include "station_routes.hpp"

namespace firmware {

/// Every route reads and writes the same list; the reset takes its own port.
// uses-cert: stamp GOLD 2419-5D2D-DA53-5881
StationRoutes::StationRoutes(const StationPorts& ports,
                             const api::ICommandGate& gate) noexcept
    : list(ports.list, gate),
      remove(ports.list, gate),
      reorder(ports.list, gate),
      reset(ports.reset, gate)
{
}

}  // namespace firmware
