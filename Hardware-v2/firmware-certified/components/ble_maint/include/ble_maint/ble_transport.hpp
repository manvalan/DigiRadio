// uses-cert: stamp-file GOLD 4260-2828-7C3C-57B3
/// @file
/// Seam over the BLE stack of the maintenance link.
#pragma once

#include <cstdint>
#include <expected>

#include "ble_maint/advertising_policy.hpp"
#include "ble_maint/password_record.hpp"

namespace ble_maint {

/// Why the transport could not start.
enum class TransportError {
    /// The stack or the secure link could not be set up.
    StartFailed,
};

/// The BLE stack, as the service needs it: secure link set up with the SRP
/// verifier of the record, advertising on and off. The adapter that talks to
/// NimBLE and protocomm implements it, for the target only.
// uses-cert: stamp GOLD AC72-EB42-3D9B-4A9B
class IBleTransport {
public:
    /// Lets the concrete transport release its resources.
    virtual ~IBleTransport() = default;

    /// Starts the secure link with the salt and verifier of the record.
    [[nodiscard]] virtual std::expected<void, TransportError> start(
        const PasswordRecord& record) = 0;

    /// Advertises in the mode, every intervalMs; Off stops advertising.
    virtual void advertise(AdvertisingMode mode, std::uint32_t intervalMs) = 0;

    /// Stops the link and the advertising.
    virtual void stop() = 0;
};

}  // namespace ble_maint
