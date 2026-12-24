// uses-cert: stamp-file GOLD 4BCF-4512-0670-A5B6
/// @file
/// The listening side over its parts.
#include "listen_side.hpp"

namespace firmware {

/// The station asked with a switch-on goes to the memory the resume reads.
// uses-cert: stamp GOLD 225C-2669-303E-90E3
ListenSide::ListenSide(const ListenSideParts& parts) noexcept
    : clock(parts.uptime),
      last(parts.choice, clock),
      starter(composition::ListenPorts{parts.dispatcher, parts.control, last,
                                       parts.preference})
{
}

}  // namespace firmware
