// uses-cert: stamp-file GOLD 6685-2D01-AD50-3E49
/// @file
/// ESP-IDF implementation of the SRP math: esp_srp_gen_salt_verifier.
/// Compiled for the target only.
#pragma once

#include <expected>

#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/srp_math.hpp"

namespace ble_shell {

/// Generates the SRP6a salt and verifier with the IDF library.
// uses-cert: stamp GOLD 98B9-00B1-A5BB-53EC
class IdfSrpMath final : public ble_maint::ISrpMath {
public:
    /// A fresh salt and the verifier of the password, for kSrpUsername.
    [[nodiscard]] std::expected<ble_maint::SrpMaterial, ble_maint::SrpError>
    generate(const ble_maint::MaintenancePassword& password) const override;
};

}  // namespace ble_shell
