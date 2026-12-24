// uses-cert: stamp-file GOLD 722C-5155-6087-D8E0
/// @file
/// Seam over the SRP6a salt and verifier of a new password.
#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <vector>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/maintenance_password.hpp"

namespace ble_maint {

/// Why the SRP material could not be generated.
enum class SrpError {
    /// The crypto library refused or failed the generation.
    GenerateFailed,
};

/// Salt and verifier of a password, as the Bluetooth security needs them.
// uses-cert: stamp GOLD 1960-B320-4CC7-5EA4
struct SrpMaterial {
    /// Random salt chosen by the generator.
    std::array<std::uint8_t, kSrpSaltBytes> salt;
    /// The SRP verifier.
    std::vector<std::uint8_t> verifier;
};

/// Generates the SRP salt and verifier of a new password. The real one
/// forwards to esp_srp_gen_salt_verifier; tests use a fake.
// uses-cert: stamp GOLD DCB0-0569-1CC2-D17E
class ISrpMath {
public:
    /// Lets the concrete math release its resources.
    virtual ~ISrpMath() = default;

    /// A fresh salt and the verifier of the password with that salt.
    [[nodiscard]] virtual std::expected<SrpMaterial, SrpError> generate(
        const MaintenancePassword& password) const = 0;
};

}  // namespace ble_maint
