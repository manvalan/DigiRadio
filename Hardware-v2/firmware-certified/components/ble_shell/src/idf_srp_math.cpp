// uses-cert: stamp-file GOLD 6D54-811E-E6CA-0707
/// @file
/// SRP6a salt and verifier forwarder. The buffers of the library are copied
/// and freed here, the verifier copy is the only one that outlives the call.

#include "ble_shell/idf_srp_math.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string_view>

#include "esp_srp.h"

namespace ble_shell {

namespace {

/// What esp_srp_gen_salt_verifier gives: two buffers it allocated, the salt of
/// the size asked for and the verifier with its length.
// uses-cert: stamp GOLD 66A9-E484-9FE8-6A99
struct RawSrp {
    /// Salt allocated by the library.
    char* salt = nullptr;
    /// Verifier allocated by the library.
    char* verifier = nullptr;
    /// Bytes of the verifier.
    int verifierLength = 0;
};

/// Calls the library for the password; true when it succeeded.
// uses-cert: stamp GOLD CEC4-805C-7E45-3543
bool generateRaw(std::string_view password, RawSrp& raw)
{
    const int code = esp_srp_gen_salt_verifier(
        ble_maint::kSrpUsername, static_cast<int>(
            std::strlen(ble_maint::kSrpUsername)),
        password.data(), static_cast<int>(password.size()), &raw.salt,
        static_cast<int>(ble_maint::kSrpSaltBytes), &raw.verifier,
        &raw.verifierLength);
    return code == 0;
}

/// Copies the buffers into the material, when the library gave both.
// uses-cert: stamp GOLD 3E5B-C770-FFDC-5387
std::optional<ble_maint::SrpMaterial> copyOf(const RawSrp& raw)
{
    if (raw.salt == nullptr || raw.verifier == nullptr ||
        raw.verifierLength <= 0) {
        return std::nullopt;
    }
    ble_maint::SrpMaterial material{};
    std::copy_n(raw.salt, ble_maint::kSrpSaltBytes, material.salt.begin());
    material.verifier.assign(raw.verifier, raw.verifier + raw.verifierLength);
    return material;
}

/// Frees the two buffers of the library.
// uses-cert: stamp GOLD E8C6-B945-7488-56BE
void release(RawSrp& raw)
{
    std::free(raw.salt);
    std::free(raw.verifier);
}

}  // namespace

std::expected<ble_maint::SrpMaterial, ble_maint::SrpError>
// uses-cert: stamp GOLD 8017-E496-3D54-C6E7
IdfSrpMath::generate(const ble_maint::MaintenancePassword& password) const
{
    RawSrp raw;
    const bool generated = generateRaw(password.reveal(), raw);
    const auto material = generated ? copyOf(raw) : std::nullopt;
    release(raw);
    if (!material) {
        return std::unexpected(ble_maint::SrpError::GenerateFailed);
    }
    return *material;
}

}  // namespace ble_shell
