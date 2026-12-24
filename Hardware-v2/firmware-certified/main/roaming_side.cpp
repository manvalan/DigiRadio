// uses-cert: stamp-file GOLD 11C3-6899-DB67-1FD1
/// @file
/// Construction of the roaming group.
#include "wiring.hpp"

#include "boot/wifi_roam_constants.hpp"

namespace firmware {

/// The roaming reads the station through the seam; it never moves while an
/// update is being received.
// uses-cert: stamp GOLD 967F-223B-F9FC-2A60
Roaming::Roaming(RadioSeams& radio, boot_shell::WifiStation& station,
                 boot::IOtaSink& sink)
    : update(sink),
      guard(update),
      radio(radio.roaming, radio.scan.turn),
      service(this->radio, update, status),
      poll(service, boot::kRoamPoll),
      loop(station, poll)
{
}

}  // namespace firmware
