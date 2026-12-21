// uses-cert: stamp-file GOLD DF86-C71E-BD91-B80D
/// @file
/// ESP-IDF implementation of the password hasher: PBKDF2-HMAC-SHA256 through
/// mbedtls. Compiled for the target only.
#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <span>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/password_hasher.hpp"

namespace ble_shell {

/// Derives the hash with kPbkdf2Iterations. One call, no decision.
// uses-cert: stamp GOLD 74BC-7974-5CCC-4C6B
class IdfPasswordHasher final : public ble_maint::IPasswordHasher {
public:
    /// PBKDF2-HMAC-SHA256 of the password with the salt.
    [[nodiscard]] std::expected<
        std::array<std::uint8_t, ble_maint::kPasswordHashBytes>,
        ble_maint::HashError>
    derive(const ble_maint::MaintenancePassword& password,
           std::span<const std::uint8_t, ble_maint::kHashSaltBytes> salt)
        const override;
};

}  // namespace ble_shell
