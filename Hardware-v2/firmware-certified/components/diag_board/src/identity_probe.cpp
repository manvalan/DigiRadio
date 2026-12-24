// uses-cert: stamp-file GOLD 3E32-4026-8A68-1C4F
/// @file
/// Periodic read of the identity.

#include "diag_board/identity_probe.hpp"

#include "diag_board/diag_board_constants.hpp"

namespace diag {

// uses-cert: stamp GOLD D422-C388-A2CA-F379
void IdentityProbe::tick(core::Instant<core::ms> now)
{
    if (readAt_ && now - *readAt_ < kIdentityRefresh) {
        return;
    }
    readAt_ = now;
    parts_.eui.onRead(parts_.eeprom.readEui64(), now);
}

}  // namespace diag
