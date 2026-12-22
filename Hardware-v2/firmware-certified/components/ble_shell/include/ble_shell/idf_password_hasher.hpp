// uses-cert: stamp-file GOLD 1D7A-7C37-8488-F5ED
/// @file
/// ESP-IDF implementation of the password hasher: PBKDF2-HMAC-SHA256 through
/// the PSA API of mbedtls 4. Compiled for the target only.
#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <span>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/password_hasher.hpp"
#include "ble_maint/pbkdf2_iterations.hpp"

namespace ble_shell {

/// Derives the hash with the iterations it is given. One call, no decision.
// uses-cert: stamp GOLD 4472-A2E6-0A60-54D6
class IdfPasswordHasher final : public ble_maint::IPasswordHasher {
public:
    /// PBKDF2-HMAC-SHA256 of the password with the salt and the iterations.
    [[nodiscard]] std::expected<
        std::array<std::uint8_t, ble_maint::kPasswordHashBytes>,
        ble_maint::HashError>
    derive(const ble_maint::MaintenancePassword& password,
           std::span<const std::uint8_t, ble_maint::kHashSaltBytes> salt,
           ble_maint::Pbkdf2Iterations iterations) const override;
};

}  // namespace ble_shell
