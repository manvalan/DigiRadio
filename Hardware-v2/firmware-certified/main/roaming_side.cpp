// uses-cert: stamp-file GOLD 5A6D-FBAE-17A7-A3C2
/// @file
/// Construction of the roaming group.
#include "wiring.hpp"

#include "boot/wifi_roam_constants.hpp"

namespace firmware {

/// The roaming reads the station through the seam; it never moves while the
/// flash is busy.
// uses-cert: stamp GOLD 1871-55E6-CFE3-E815
Roaming::Roaming(RadioSeams& radio, boot_shell::WifiStation& station,
                 boot::IOtaSink& sink)
    : update(sink),
      guard(update),
      radio(radio.roaming, radio.scan.turn),
      service(this->radio, guard.busy, status),
      poll(service, boot::kRoamPoll),
      loop(station, poll)
{
}

}  // namespace firmware
