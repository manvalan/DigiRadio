// uses-cert: stamp-file GOLD F548-972B-6441-F05E
/// @file
/// Seam over the salted hash of the password (PBKDF2-HMAC-SHA256).
#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <span>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/pbkdf2_iterations.hpp"

namespace ble_maint {

/// Why a hash could not be derived.
enum class HashError {
    /// The crypto library refused or failed the derivation.
    DeriveFailed,
};

/// Derives the salted hash of a maintenance password. The real one forwards
/// to the crypto library; tests use a fake.
// uses-cert: stamp GOLD B8B6-350A-99A7-B6EB
class IPasswordHasher {
public:
    /// Lets the concrete hasher release its resources.
    virtual ~IPasswordHasher() = default;

    /// The hash of the password with the salt after that many iterations,
    /// kPasswordHashBytes long.
    [[nodiscard]] virtual std::expected<
        std::array<std::uint8_t, kPasswordHashBytes>, HashError>
    derive(const MaintenancePassword& password,
           std::span<const std::uint8_t, kHashSaltBytes> salt,
           Pbkdf2Iterations iterations) const = 0;
};

}  // namespace ble_maint
