// uses-cert: stamp-file GOLD B90A-59DA-44E3-03AF
/// @file
/// Construction of the roaming group.
#include "wiring.hpp"

#include "boot/wifi_roam_constants.hpp"

namespace firmware {

/// The roaming reads the station through the seam; it never moves while an
/// update is being received.
// uses-cert: stamp GOLD FB9F-5F13-3B16-0469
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
