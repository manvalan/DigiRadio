// uses-cert: stamp-file GOLD 1DDC-DA1D-6DA8-0D5F
/// @file
/// What a board without Wi-Fi credentials does. It never opens an access
/// point: the other way in is the maintenance BLE, and with neither the board
/// goes to the safe image.
#pragma once

#include <cstdint>

#include "boot/ble_status.hpp"
#include "boot/credential_presence.hpp"
#include "core/point.hpp"

namespace boot {

/// What the policy asks for.
enum class NoCredentialsVerdict : std::uint8_t {
    /// Stay in this image.
    Stay,
    /// Leave for the safe image.
    GoToSafe,
};

/// Goes to safe when the credentials are missing, the BLE offers no way in
/// and the delay since the start has passed. While the BLE has not been
/// checked yet it waits, and a BLE stack that failed offers no way in only
/// after kBleDownAfterFailures failures in a row. Once GoToSafe, it stays so.
// uses-cert: stamp GOLD 5324-CD5E-E60A-9578
class NoCredentialsPolicy {
public:
    /// Counts the delay from the given instant.
    explicit NoCredentialsPolicy(core::Instant<core::ms> start) noexcept;

    /// Takes in what the board shows at the given instant.
    void observe(CredentialPresence presence, BleStatus ble,
                 BleFailureCount failures,
                 core::Instant<core::ms> now) noexcept;

    /// The decision reached so far.
    [[nodiscard]] NoCredentialsVerdict verdict() const noexcept;

private:
    core::Instant<core::ms> start_;
    NoCredentialsVerdict verdict_ = NoCredentialsVerdict::Stay;
};

}  // namespace boot
