// uses-cert: stamp-file GOLD 7657-5933-5A20-7320
/// @file
/// PBKDF2-HMAC-SHA256 forwarder, through the PSA key derivation API of
/// mbedtls 4 (TF-PSA-Crypto).

#include "ble_shell/idf_password_hasher.hpp"

#include <string_view>

#include "psa/crypto.h"

namespace ble_shell {

namespace {

/// What one derivation reads.
// uses-cert: stamp GOLD A7B4-23FD-D910-9893
struct DeriveInput {
    std::string_view text;
    std::span<const std::uint8_t, ble_maint::kHashSaltBytes> salt;
    ble_maint::Pbkdf2Iterations iterations;
};

/// The operation of PBKDF2 with HMAC-SHA256, set up with the iterations.
// uses-cert: stamp GOLD 736C-580D-24FE-2D57
psa_status_t setUp(psa_key_derivation_operation_t& operation,
                   ble_maint::Pbkdf2Iterations iterations)
{
    const psa_status_t status = psa_key_derivation_setup(
        &operation, PSA_ALG_PBKDF2_HMAC(PSA_ALG_SHA_256));
    if (status != PSA_SUCCESS) {
        return status;
    }
    return psa_key_derivation_input_integer(
        &operation, PSA_KEY_DERIVATION_INPUT_COST,
        iterations.value().value());
}

/// Gives the salt and then the password to the operation.
// uses-cert: stamp GOLD 15C4-5E6D-CB82-5A73
psa_status_t feed(psa_key_derivation_operation_t& operation,
                  const DeriveInput& input)
{
    const psa_status_t status = psa_key_derivation_input_bytes(
        &operation, PSA_KEY_DERIVATION_INPUT_SALT,
        input.salt.data(), input.salt.size());
    if (status != PSA_SUCCESS) {
        return status;
    }
    return psa_key_derivation_input_bytes(
        &operation, PSA_KEY_DERIVATION_INPUT_PASSWORD,
        reinterpret_cast<const std::uint8_t*>(input.text.data()),
        input.text.size());
}

/// Runs the whole derivation into the hash; the operation is aborted by the
/// caller.
// uses-cert: stamp GOLD 2255-3477-AF69-5523
psa_status_t run(psa_key_derivation_operation_t& operation,
                 const DeriveInput& input,
                 std::array<std::uint8_t, ble_maint::kPasswordHashBytes>& hash)
{
    psa_status_t status = psa_crypto_init();
    status = status == PSA_SUCCESS ? setUp(operation, input.iterations)
                                   : status;
    status = status == PSA_SUCCESS ? feed(operation, input) : status;
    if (status != PSA_SUCCESS) {
        return status;
    }
    return psa_key_derivation_output_bytes(&operation, hash.data(),
                                           hash.size());
}

}  // namespace

std::expected<std::array<std::uint8_t, ble_maint::kPasswordHashBytes>,
              ble_maint::HashError>
// uses-cert: stamp GOLD 147E-71CA-6F5E-1C5B
IdfPasswordHasher::derive(
    const ble_maint::MaintenancePassword& password,
    std::span<const std::uint8_t, ble_maint::kHashSaltBytes> salt,
    ble_maint::Pbkdf2Iterations iterations) const
{
    std::array<std::uint8_t, ble_maint::kPasswordHashBytes> hash{};
    psa_key_derivation_operation_t operation =
        PSA_KEY_DERIVATION_OPERATION_INIT;
    const psa_status_t status = run(
        operation, DeriveInput{password.reveal(), salt, iterations}, hash);
    psa_key_derivation_abort(&operation);
    if (status != PSA_SUCCESS) {
        return std::unexpected(ble_maint::HashError::DeriveFailed);
    }
    return hash;
}

}  // namespace ble_shell
