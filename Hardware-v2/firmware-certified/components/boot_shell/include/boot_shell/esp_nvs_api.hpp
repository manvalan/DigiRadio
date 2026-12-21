// uses-cert: stamp-file GOLD 8EF3-E509-434E-F970
/// @file
/// Seam over the ESP-IDF NVS calls used for the abnormal-reset counter.
#pragma once

#include <cstdint>

#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Access to the NVS namespaces of the board. The interface has no erase
/// operation: the boot shell cannot erase NVS through it.
// uses-cert: stamp GOLD E7E5-551D-CCEE-3404
class IEspNvsApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspNvsApi() = default;

    /// Opens the namespace with the given name in the given access mode.
    [[nodiscard]] virtual EspResult<NvsSessionId> open(const char* name,
                                                       NvsAccess access) = 0;

    /// Closes a namespace opened with open().
    virtual void close(NvsSessionId session) = 0;

    /// Reads an unsigned 8-bit value stored under the key.
    [[nodiscard]] virtual EspResult<std::uint8_t> getU8(NvsSessionId session,
                                                        const char* key) = 0;

    /// Stores an unsigned 8-bit value under the key, not yet committed.
    [[nodiscard]] virtual EspResult<void> setU8(NvsSessionId session,
                                                const char* key,
                                                std::uint8_t value) = 0;

    /// Makes the stored values of the namespace durable.
    [[nodiscard]] virtual EspResult<void> commit(NvsSessionId session) = 0;
};

}  // namespace boot_shell
