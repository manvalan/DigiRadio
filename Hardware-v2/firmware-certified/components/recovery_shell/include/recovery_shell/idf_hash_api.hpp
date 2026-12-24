// uses-cert: stamp-file GOLD B09F-AFF0-2641-4F9E
/// @file
/// The hash seam over the PSA crypto of ESP-IDF. Target only.
#pragma once

#include "psa/crypto.h"
#include "recovery_shell/esp_hash_api.hpp"

namespace recovery_shell {

/// One PSA SHA-256 operation.
// uses-cert: stamp GOLD 36BB-12B2-FD41-5A0F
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
