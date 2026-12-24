// uses-cert: stamp-file GOLD E2D1-6F3E-2D0D-C91F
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
// uses-cert: stamp GOLD E25B-904E-FBAC-9CC5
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
