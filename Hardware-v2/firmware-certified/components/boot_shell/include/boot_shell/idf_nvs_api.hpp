// uses-cert: stamp-file GOLD 32F3-6FD3-E1D4-0075
/// @file
/// ESP-IDF implementation of the NVS seam. Each method forwards one call.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "boot_shell/esp_nvs_api.hpp"

namespace boot_shell {

/// Forwards every NVS call to ESP-IDF. Compiled for the target only.
// uses-cert: stamp GOLD 4E08-90FE-16F9-7E34
class IdfNvsApi final : public IEspNvsApi {
public:
    /// Starts the NVS storage; never erases it.
    [[nodiscard]] EspResult<void> initialize() override;

    /// Opens the namespace with the given name in the given access mode.
    [[nodiscard]] EspResult<NvsSessionId> open(const char* name,
                                               NvsAccess access) override;

    /// Closes a namespace opened with open().
    void close(NvsSessionId session) override;

    /// Reads an unsigned 8-bit value stored under the key.
    [[nodiscard]] EspResult<std::uint8_t> getU8(NvsSessionId session,
                                                const char* key) override;

    /// Reads the text stored under the key into the buffer.
    [[nodiscard]] EspResult<std::size_t> getString(
        NvsSessionId session, const char* key, std::span<char> buffer) override;

    /// Stores an unsigned 8-bit value under the key, not yet committed.
    [[nodiscard]] EspResult<void> setU8(NvsSessionId session,
                                        const char* key,
                                        std::uint8_t value) override;

    /// Reads the blob stored under the key.
    [[nodiscard]] EspResult<std::size_t> getBlob(
        NvsSessionId session, const char* key,
        std::span<std::uint8_t> buffer) override;

    /// Stores a blob under the key, not yet committed.
    [[nodiscard]] EspResult<void> setBlob(
        NvsSessionId session, const char* key,
        std::span<const std::uint8_t> bytes) override;

    /// Removes one key of the namespace, not yet committed.
    [[nodiscard]] EspResult<void> eraseKey(NvsSessionId session,
                                           const char* key) override;

    /// Makes the stored values of the namespace durable.
    [[nodiscard]] EspResult<void> commit(NvsSessionId session) override;
};

}  // namespace boot_shell
