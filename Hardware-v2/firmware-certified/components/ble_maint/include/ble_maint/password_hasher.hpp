// uses-cert: stamp-file GOLD 62AC-F150-1917-B9D4
/// @file
/// Seam over the salted hash of the password (PBKDF2-HMAC-SHA256).
#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <span>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/maintenance_password.hpp"

namespace ble_maint {

/// Why a hash could not be derived.
enum class HashError {
    /// The crypto library refused or failed the derivation.
    DeriveFailed,
};

/// Derives the salted hash of a maintenance password. The real one forwards
/// to the crypto library with kPbkdf2Iterations; tests use a fake.
// uses-cert: stamp GOLD A293-63CF-6EC3-621A
class IPasswordHasher {
public:
    /// Lets the concrete hasher release its resources.
    virtual ~IPasswordHasher() = default;

    /// The hash of the password with the salt, kPasswordHashBytes long.
    [[nodiscard]] virtual std::expected<
        std::array<std::uint8_t, kPasswordHashBytes>, HashError>
    derive(const MaintenancePassword& password,
           std::span<const std::uint8_t, kHashSaltBytes> salt) const = 0;
};

}  // namespace ble_maint
