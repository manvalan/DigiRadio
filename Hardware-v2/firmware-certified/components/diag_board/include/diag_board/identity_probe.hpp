// uses-cert: stamp-file GOLD ABD2-32BD-EB69-3B9B
/// @file
/// Periodic read of the identity of U3 and of the EEPROM.
#pragma once

#include <optional>

#include "core/monotonic_clock.hpp"
#include "diag_board/eui64_check.hpp"
#include "diag_board/flash_u3_check.hpp"
#include "storage/eeprom24.hpp"
#include "storage/spi_nor_flash.hpp"

namespace diag {

/// Identifies U3 and reads the EUI-64 at the first tick and then every
/// kIdentityRefresh, and gives both outcomes to their checks, so that a
/// pass stays fresh in the registry.
///
/// tick() runs on the power task, the owner of I2C and SPI3, and on no
/// other: identify() forgets the part of the flash while it works, so every
/// other use of the same SpiNorFlash must come from that task too. It
/// writes to no chip.
// uses-cert: stamp GOLD 9234-D651-CE28-B0A4
class IdentityProbe {
public:
    /// The chips it reads and the checks it feeds. All must outlive it.
    // uses-cert: stamp GOLD 4965-226D-5853-8544
    struct Parts {
        /// The flash U3 on SPI3.
        storage::SpiNorFlash& u3;
        /// The EEPROM that holds the identifier.
        storage::Eeprom24& eeprom;
        /// Check of U3.
        FlashU3Check& flash;
        /// Check of the identifier.
        Eui64Check& eui;
    };

    /// Takes the parts without talking to any chip.
    // uses-cert: stamp GOLD 5A4D-F19A-2CAA-3344
    explicit IdentityProbe(const Parts& parts) noexcept : parts_(parts) {}

    /// Reads both when a period has passed since the last read, or at once
    /// the first time.
    void tick(core::Instant<core::ms> now);

private:
    Parts parts_;
    std::optional<core::Instant<core::ms>> readAt_;
};

}  // namespace diag
