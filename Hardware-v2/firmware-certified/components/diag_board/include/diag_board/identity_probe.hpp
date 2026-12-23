// uses-cert: stamp-file GOLD C3C6-1A50-AC26-D237
/// @file
/// Periodic read of the identifier of the EEPROM.
#pragma once

#include <optional>

#include "core/monotonic_clock.hpp"
#include "diag_board/eui64_check.hpp"
#include "storage/eeprom24.hpp"

namespace diag {

/// Reads the EUI-64 at the first tick and then every kIdentityRefresh, and
/// gives the outcome to its check, so that a pass stays fresh in the
/// registry. U3 is not read here: after the boot look it belongs to
/// esp_flash (see U3Watch).
///
/// tick() runs on the power task, the owner of I2C, and on no other. It
/// writes to no chip.
// uses-cert: stamp GOLD 7C8D-00D3-CB99-F0D0
class IdentityProbe {
public:
    /// The chip it reads and the check it feeds. Both must outlive it.
    // uses-cert: stamp GOLD 68D5-6EE1-4C91-012D
    struct Parts {
        /// The EEPROM that holds the identifier.
        storage::Eeprom24& eeprom;
        /// Check of the identifier.
        Eui64Check& eui;
    };

    /// Takes the parts without talking to the chip.
    // uses-cert: stamp GOLD 5A4D-F19A-2CAA-3344
    explicit IdentityProbe(const Parts& parts) noexcept : parts_(parts) {}

    /// Reads when a period has passed since the last read, or at once the
    /// first time.
    void tick(core::Instant<core::ms> now);

private:
    Parts parts_;
    std::optional<core::Instant<core::ms>> readAt_;
};

}  // namespace diag
