// uses-cert: stamp-file GOLD E7B8-A3F8-0A67-D98D
/// @file
/// The listening side over its parts.
#include "listen_side.hpp"

namespace firmware {

/// The station asked with a switch-on goes to the memory the resume reads.
// uses-cert: stamp GOLD C545-3B99-91CC-F932
ListenSide::ListenSide(const ListenSideParts& parts) noexcept
    : clock(parts.uptime),
      last(parts.choice, clock),
      starter(composition::ListenPorts{parts.dispatcher, parts.control, last,
                                       parts.preference})
{
}

}  // namespace firmware
