// uses-cert: stamp-file GOLD 4D27-1DF9-1D83-3551
/// @file
/// SHA-256 through PSA.

#include "recovery_shell/idf_hash_api.hpp"

#include <cstdint>

namespace recovery_shell {

namespace {

/// The status of a PSA call as a result.
// uses-cert: stamp GOLD E4FD-5E7C-4971-B12A
boot_shell::EspResult<void> resultOf(psa_status_t status)
{
    if (status != PSA_SUCCESS) {
        return std::unexpected(static_cast<boot_shell::EspCode>(status));
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD B2A2-DFF4-7F88-D78E
boot_shell::EspResult<void> IdfHashApi::begin()
{
    restart();
    return resultOf(psa_crypto_init()).and_then([this] {
        return resultOf(psa_hash_setup(&operation_, PSA_ALG_SHA_256));
    });
}

/// Drops an operation left unfinished.
// uses-cert: stamp GOLD 1E41-FED1-FD0C-9909
void IdfHashApi::restart() noexcept
{
    static_cast<void>(psa_hash_abort(&operation_));
    operation_ = PSA_HASH_OPERATION_INIT;
}

// uses-cert: stamp GOLD A845-CE1F-BEB1-6745
boot_shell::EspResult<void> IdfHashApi::add(std::span<const std::byte> data)
{
    return resultOf(psa_hash_update(
        &operation_, reinterpret_cast<const std::uint8_t*>(data.data()),
        data.size()));
}

// uses-cert: stamp GOLD BB34-AC9B-F62B-4D64
boot_shell::EspResult<DigestBytes> IdfHashApi::finish()
{
    DigestBytes digest{};
    std::size_t length = 0;
    return resultOf(psa_hash_finish(&operation_, digest.data(),
                                    digest.size(), &length))
        .transform([&digest] { return digest; });
}

}  // namespace recovery_shell
