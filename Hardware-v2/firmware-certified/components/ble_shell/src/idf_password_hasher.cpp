// uses-cert: stamp-file GOLD 5F74-D0E0-AD1B-E9E8
/// @file
/// PBKDF2-HMAC-SHA256 forwarder, through the PSA key derivation API of
/// mbedtls 4 (TF-PSA-Crypto).

#include "ble_shell/idf_password_hasher.hpp"

#include <string_view>

#include "psa/crypto.h"

namespace ble_shell {

namespace {

/// What one derivation reads.
// uses-cert: stamp GOLD 0FB5-CBC1-4A3F-8268
struct DeriveInput {
    std::string_view text;
    std::span<const std::uint8_t, ble_maint::kHashSaltBytes> salt;
    ble_maint::Pbkdf2Iterations iterations;
};

/// The operation of PBKDF2 with HMAC-SHA256, set up with the iterations.
// uses-cert: stamp GOLD 111B-4D39-D73E-86D6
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
// uses-cert: stamp GOLD 1729-1E99-A5AC-9FAA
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
// uses-cert: stamp GOLD 9FF5-B06E-473B-30AC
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
// uses-cert: stamp GOLD E428-90F9-1F25-B438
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
