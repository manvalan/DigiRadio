// uses-cert: stamp-file GOLD 4152-8543-F6DB-32DE
/// @file
/// PBKDF2-HMAC-SHA256 forwarder, through the PSA key derivation API of
/// mbedtls 4 (TF-PSA-Crypto).

#include "ble_shell/idf_password_hasher.hpp"

#include <string_view>

#include "psa/crypto.h"

namespace ble_shell {

namespace {

/// The operation of PBKDF2 with HMAC-SHA256, set up with the iterations.
// uses-cert: stamp GOLD 3988-B34B-1A72-D20C
psa_status_t setUp(psa_key_derivation_operation_t& operation)
{
    const psa_status_t status = psa_key_derivation_setup(
        &operation, PSA_ALG_PBKDF2_HMAC(PSA_ALG_SHA_256));
    if (status != PSA_SUCCESS) {
        return status;
    }
    return psa_key_derivation_input_integer(
        &operation, PSA_KEY_DERIVATION_INPUT_COST,
        ble_maint::kPbkdf2Iterations);
}

/// Gives the salt and then the password to the operation.
// uses-cert: stamp GOLD DF8F-0C49-B110-4893
psa_status_t feed(psa_key_derivation_operation_t& operation,
                  std::string_view text,
                  std::span<const std::uint8_t, ble_maint::kHashSaltBytes> salt)
{
    const psa_status_t status = psa_key_derivation_input_bytes(
        &operation, PSA_KEY_DERIVATION_INPUT_SALT, salt.data(), salt.size());
    if (status != PSA_SUCCESS) {
        return status;
    }
    return psa_key_derivation_input_bytes(
        &operation, PSA_KEY_DERIVATION_INPUT_PASSWORD,
        reinterpret_cast<const std::uint8_t*>(text.data()), text.size());
}

/// Runs the whole derivation into the hash; the operation is aborted by the
/// caller.
// uses-cert: stamp GOLD B31C-A1C6-A36C-73BD
psa_status_t run(psa_key_derivation_operation_t& operation,
                 std::string_view text,
                 std::span<const std::uint8_t, ble_maint::kHashSaltBytes> salt,
                 std::array<std::uint8_t, ble_maint::kPasswordHashBytes>& hash)
{
    psa_status_t status = psa_crypto_init();
    status = status == PSA_SUCCESS ? setUp(operation) : status;
    status = status == PSA_SUCCESS ? feed(operation, text, salt) : status;
    if (status != PSA_SUCCESS) {
        return status;
    }
    return psa_key_derivation_output_bytes(&operation, hash.data(),
                                           hash.size());
}

}  // namespace

std::expected<std::array<std::uint8_t, ble_maint::kPasswordHashBytes>,
              ble_maint::HashError>
// uses-cert: stamp GOLD 0905-DC47-5DFF-368C
IdfPasswordHasher::derive(
    const ble_maint::MaintenancePassword& password,
    std::span<const std::uint8_t, ble_maint::kHashSaltBytes> salt) const
{
    std::array<std::uint8_t, ble_maint::kPasswordHashBytes> hash{};
    psa_key_derivation_operation_t operation =
        PSA_KEY_DERIVATION_OPERATION_INIT;
    const psa_status_t status = run(operation, password.reveal(), salt, hash);
    psa_key_derivation_abort(&operation);
    if (status != PSA_SUCCESS) {
        return std::unexpected(ble_maint::HashError::DeriveFailed);
    }
    return hash;
}

}  // namespace ble_shell
