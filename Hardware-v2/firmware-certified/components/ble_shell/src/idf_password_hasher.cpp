// uses-cert: stamp-file GOLD 22F5-E344-2B3D-B284
/// @file
/// PBKDF2-HMAC-SHA256 forwarder.

#include "ble_shell/idf_password_hasher.hpp"

#include <string_view>

#include "mbedtls/md.h"
#include "mbedtls/pkcs5.h"

namespace ble_shell {

std::expected<std::array<std::uint8_t, ble_maint::kPasswordHashBytes>,
              ble_maint::HashError>
// uses-cert: stamp GOLD 5EFE-0458-4038-E41E
IdfPasswordHasher::derive(
    const ble_maint::MaintenancePassword& password,
    std::span<const std::uint8_t, ble_maint::kHashSaltBytes> salt) const
{
    std::array<std::uint8_t, ble_maint::kPasswordHashBytes> hash{};
    const std::string_view text = password.reveal();
    const int code = mbedtls_pkcs5_pbkdf2_hmac_ext(
        MBEDTLS_MD_SHA256,
        reinterpret_cast<const unsigned char*>(text.data()), text.size(),
        salt.data(), salt.size(), ble_maint::kPbkdf2Iterations, hash.size(),
        hash.data());
    if (code != 0) {
        return std::unexpected(ble_maint::HashError::DeriveFailed);
    }
    return hash;
}

}  // namespace ble_shell
