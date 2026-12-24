// uses-cert: stamp-file GOLD FD76-3D54-45B5-648D
/// @file
/// The listening side over its parts.
#include "listen_side.hpp"

namespace firmware {

/// The station asked with a switch-on goes to the memory the resume reads.
// uses-cert: stamp GOLD 2A36-F874-5392-91D5
ListenSide::ListenSide(const ListenSideParts& parts) noexcept
    : clock(parts.uptime),
      last(parts.choice, clock),
      starter(composition::ListenPorts{parts.dispatcher, parts.control, last,
                                       parts.preference, parts.restart})
{
}

}  // namespace firmware
