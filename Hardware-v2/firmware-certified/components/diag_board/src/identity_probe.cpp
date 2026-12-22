// uses-cert: stamp-file GOLD 594D-5EE3-D797-AE9E
/// @file
/// Periodic read of the identity.

#include "diag_board/identity_probe.hpp"

#include "diag_board/diag_board_constants.hpp"

namespace diag {

// uses-cert: stamp GOLD C695-8B78-777A-1011
void IdentityProbe::tick(core::Instant<core::ms> now)
{
    if (readAt_ && now - *readAt_ < kIdentityRefresh) {
        return;
    }
    readAt_ = now;
    const platform::PlatformStatus identified =
        parts_.u3.identify(kU3Parts);
    parts_.flash.onIdentify(identified, parts_.u3.identity(), now);
    parts_.eui.onRead(parts_.eeprom.readEui64(), now);
}

}  // namespace diag
