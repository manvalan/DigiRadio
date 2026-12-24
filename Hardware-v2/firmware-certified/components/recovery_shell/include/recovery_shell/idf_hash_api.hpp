// uses-cert: stamp-file GOLD 70BC-4151-8AB1-AECB
/// @file
/// The hash seam over the PSA crypto of ESP-IDF. Target only.
#pragma once

#include "psa/crypto.h"
#include "recovery_shell/esp_hash_api.hpp"

namespace recovery_shell {

/// One PSA SHA-256 operation.
// uses-cert: stamp GOLD B54C-4425-7511-5AED
class IdfHashApi final : public IEspHashApi {
public:
    /// Initialises PSA and starts an operation.
    [[nodiscard]] boot_shell::EspResult<void> begin() override;

    /// psa_hash_update.
    [[nodiscard]] boot_shell::EspResult<void> add(
        std::span<const std::byte> data) override;

    /// psa_hash_finish.
    [[nodiscard]] boot_shell::EspResult<DigestBytes> finish() override;

private:
    void restart() noexcept;

    psa_hash_operation_t operation_ = PSA_HASH_OPERATION_INIT;
};

}  // namespace recovery_shell
