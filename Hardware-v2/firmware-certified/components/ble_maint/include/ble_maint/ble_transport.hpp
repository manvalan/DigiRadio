// uses-cert: stamp-file GOLD 5A79-A553-9281-D63E
/// @file
/// Seam over the BLE stack of the maintenance link.
#pragma once

#include <cstdint>
#include <expected>

#include "ble_maint/advertising_policy.hpp"
#include "ble_maint/password_record.hpp"
#include "core/quantity.hpp"

namespace ble_maint {

/// Why the transport could not start or advertise.
enum class TransportError {
    /// The stack or the secure link could not be set up.
    StartFailed,
    /// The default event loop does not exist: the stack was not started.
    NoEventLoop,
    /// The stack cannot be stopped yet; ask again.
    NotReady,
};

/// The BLE stack, as the service needs it: secure link set up with the SRP
/// verifier of the record, advertising on and off. The adapter that talks to
/// NimBLE and protocomm implements it, for the target only.
// uses-cert: stamp GOLD 5600-D8C9-BA53-2E9A
class IBleTransport {
public:
    /// Lets the concrete transport release its resources.
    virtual ~IBleTransport() = default;

    /// Starts the secure link with the salt and verifier of the record.
    [[nodiscard]] virtual std::expected<void, TransportError> start(
        const PasswordRecord& record) = 0;

    /// Advertises in the mode, once per interval; Off stops advertising.
    /// Fails when the stack could not be brought back up to advertise, and
    /// with NotReady when it cannot be stopped yet.
    [[nodiscard]] virtual std::expected<void, TransportError> advertise(
        AdvertisingMode mode, core::Delay<core::ms> interval) = 0;

    /// Stops the link and the advertising.
    virtual void stop() = 0;
};

}  // namespace ble_maint
