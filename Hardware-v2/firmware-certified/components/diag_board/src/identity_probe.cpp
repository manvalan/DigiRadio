// uses-cert: stamp-file GOLD 5B5E-7EDD-EA3F-7BC0
/// @file
/// Periodic read of the identity.

#include "diag_board/identity_probe.hpp"

#include "diag_board/diag_board_constants.hpp"

namespace diag {

// uses-cert: stamp GOLD 7FCA-B317-1244-9221
void IdentityProbe::tick(core::Instant<core::ms> now)
{
    if (readAt_ && now - *readAt_ < kIdentityRefresh) {
        return;
    }
    readAt_ = now;
    parts_.eui.onRead(parts_.eeprom.readEui64(), now);
}

}  // namespace diag
