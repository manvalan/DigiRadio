// uses-cert: stamp-file GOLD 11F8-F5D1-84DE-0FC0
/// @file
/// SHA-256 through PSA.

#include "recovery_shell/idf_hash_api.hpp"

#include <cstdint>

namespace recovery_shell {

namespace {

/// The status of a PSA call as a result.
// uses-cert: stamp GOLD 9D56-3A76-5862-A9B6
boot_shell::EspResult<void> resultOf(psa_status_t status)
{
    if (status != PSA_SUCCESS) {
        return std::unexpected(static_cast<boot_shell::EspCode>(status));
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD 9D9B-0EB0-53B0-C230
boot_shell::EspResult<void> IdfHashApi::begin()
{
    restart();
    return resultOf(psa_crypto_init()).and_then([this] {
        return resultOf(psa_hash_setup(&operation_, PSA_ALG_SHA_256));
    });
}

/// Drops an operation left unfinished.
// uses-cert: stamp GOLD 9485-19BF-83CA-D3C0
void IdfHashApi::restart() noexcept
{
    static_cast<void>(psa_hash_abort(&operation_));
    operation_ = PSA_HASH_OPERATION_INIT;
}

// uses-cert: stamp GOLD AABF-E176-A6D8-7CD7
boot_shell::EspResult<void> IdfHashApi::add(std::span<const std::byte> data)
{
    return resultOf(psa_hash_update(
        &operation_, reinterpret_cast<const std::uint8_t*>(data.data()),
        data.size()));
}

// uses-cert: stamp GOLD 866B-31F6-667D-5BF7
boot_shell::EspResult<DigestBytes> IdfHashApi::finish()
{
    DigestBytes digest{};
    std::size_t length = 0;
    return resultOf(psa_hash_finish(&operation_, digest.data(),
                                    digest.size(), &length))
        .transform([&digest] { return digest; });
}

}  // namespace recovery_shell
