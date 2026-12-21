// uses-cert: stamp-file GOLD D84B-DD55-D30C-C997
/// @file
/// ESP-IDF implementation of the NVS seam. Each method forwards one call.
#pragma once

#include <cstdint>

#include "boot_shell/esp_nvs_api.hpp"

namespace boot_shell {

/// Forwards every NVS call to ESP-IDF. Compiled for the target only.
// uses-cert: stamp GOLD 8A0D-E428-7DCF-46F5
class IdfNvsApi final : public IEspNvsApi {
public:
    /// Opens the namespace with the given name in the given access mode.
    [[nodiscard]] EspResult<NvsSessionId> open(const char* name,
                                               NvsAccess access) override;

    /// Closes a namespace opened with open().
    void close(NvsSessionId session) override;

    /// Reads an unsigned 8-bit value stored under the key.
    [[nodiscard]] EspResult<std::uint8_t> getU8(NvsSessionId session,
                                                const char* key) override;

    /// Stores an unsigned 8-bit value under the key, not yet committed.
    [[nodiscard]] EspResult<void> setU8(NvsSessionId session,
                                        const char* key,
                                        std::uint8_t value) override;

    /// Makes the stored values of the namespace durable.
    [[nodiscard]] EspResult<void> commit(NvsSessionId session) override;
};

}  // namespace boot_shell
