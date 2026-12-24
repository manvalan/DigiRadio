// uses-cert: stamp-file GOLD 8F9C-E394-E31F-8D38
/// @file
/// Identity of the board for the health card, kept in memory.
#pragma once

#include <optional>

#include "boot/app_identity.hpp"

namespace composition {

/// Gives the health card the identity read during the start. The running
/// image is known when the cache is built; the EEPROM identifier is
/// recorded by the start step that reads the EEPROM, before the HTTP
/// server starts, so a read never touches a bus and never races a write.
// uses-cert: stamp GOLD 243B-A484-2880-208D
class AppIdentityCache final : public boot::IAppIdentitySource {
public:
    /// Starts with the running image and no identifier.
    explicit AppIdentityCache(boot::ImageIdentity image) noexcept;

    /// Records the identifier the EEPROM gave; an empty one stays empty, so
    /// the card shows the serial number as unknown.
    void recordEui64(const std::optional<boot::Eui64>& eui64) noexcept;

    /// The identity recorded so far; the chips are left not verified, as
    /// ChipIdentitySource reads them from the diagnostics.
    [[nodiscard]] boot::AppIdentity identity() const override;

private:
    boot::AppIdentity cached_;
};

}  // namespace composition
