// uses-cert: stamp-file GOLD 2EB1-C8E8-3006-455C
/// @file
/// What a board without Wi-Fi credentials does. It never opens an access
/// point: the other way in is the maintenance BLE, and with neither the board
/// goes to the safe image.
#pragma once

#include <cstdint>

#include "boot/ble_status.hpp"
#include "boot/credential_presence.hpp"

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
/// checked yet it waits. Once GoToSafe, it stays so.
// uses-cert: stamp GOLD 3A26-6F49-EC85-2975
class NoCredentialsPolicy {
public:
    /// Counts the delay from the given uptime.
    explicit NoCredentialsPolicy(std::uint32_t startMs) noexcept;

    /// Takes in what the board shows at the given uptime.
    void observe(CredentialPresence presence, BleStatus ble,
                 std::uint32_t nowMs) noexcept;

    /// The decision reached so far.
    [[nodiscard]] NoCredentialsVerdict verdict() const noexcept;

private:
    std::uint32_t startMs_;
    NoCredentialsVerdict verdict_ = NoCredentialsVerdict::Stay;
};

}  // namespace boot
