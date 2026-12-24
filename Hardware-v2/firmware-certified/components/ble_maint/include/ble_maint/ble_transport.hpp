// uses-cert: stamp-file GOLD 7E56-0872-E5DE-80D3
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
};

/// The BLE stack, as the service needs it: secure link set up with the SRP
/// verifier of the record, advertising on and off. The adapter that talks to
/// NimBLE and protocomm implements it, for the target only.
// uses-cert: stamp GOLD FE0F-AC92-E379-7A3B
class IBleTransport {
public:
    /// Lets the concrete transport release its resources.
    virtual ~IBleTransport() = default;

    /// Starts the secure link with the salt and verifier of the record.
    [[nodiscard]] virtual std::expected<void, TransportError> start(
        const PasswordRecord& record) = 0;

    /// Advertises in the mode, once per interval; Off stops advertising.
    /// Fails when the stack could not be brought back up to advertise.
    [[nodiscard]] virtual std::expected<void, TransportError> advertise(
        AdvertisingMode mode, core::Delay<core::ms> interval) = 0;

    /// Stops the link and the advertising.
    virtual void stop() = 0;
};

}  // namespace ble_maint
