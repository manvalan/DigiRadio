// uses-cert: stamp-file GOLD 3E3C-11F0-6266-1B85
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

/// What esp_srp_gen_salt_verifier gives: two buffers it allocated and their
/// lengths.
// uses-cert: stamp GOLD AB66-F611-A014-444B
struct RawSrp {
    /// Salt allocated by the library.
    char* salt = nullptr;
    /// Verifier allocated by the library.
    char* verifier = nullptr;
    /// Bytes of the salt.
    int saltLength = 0;
    /// Bytes of the verifier.
    int verifierLength = 0;
};

/// Calls the library for the password; true when it succeeded.
// uses-cert: stamp GOLD 116D-A14C-BDB6-25CB
bool generateRaw(std::string_view password, RawSrp& raw)
{
    const int code = esp_srp_gen_salt_verifier(
        ble_maint::kSrpUsername, static_cast<int>(
            std::strlen(ble_maint::kSrpUsername)),
        password.data(), static_cast<int>(password.size()), &raw.salt,
        &raw.saltLength, &raw.verifier, &raw.verifierLength);
    return code == 0;
}

/// Copies the buffers into the material, when the salt has the exact size.
// uses-cert: stamp GOLD 39DB-1D0E-90CB-929A
std::optional<ble_maint::SrpMaterial> copyOf(const RawSrp& raw)
{
    if (static_cast<std::size_t>(raw.saltLength) != ble_maint::kSrpSaltBytes) {
        return std::nullopt;
    }
    ble_maint::SrpMaterial material{};
    std::copy_n(raw.salt, raw.saltLength, material.salt.begin());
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
