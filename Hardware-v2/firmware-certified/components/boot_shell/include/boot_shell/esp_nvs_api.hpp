// uses-cert: stamp-file GOLD 8F00-E6F3-C6F5-2B19
/// @file
/// Seam over the ESP-IDF NVS calls used for the abnormal-reset counter.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Access to the NVS namespaces of the board. The interface has no erase
/// operation: the boot shell cannot erase NVS through it.
// uses-cert: stamp GOLD 2099-3BA9-DF11-49DA
class IEspNvsApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspNvsApi() = default;

    /// Opens the namespace with the given name in the given access mode.
    [[nodiscard]] virtual EspResult<NvsSessionId> open(const char* name,
                                                       NvsAccess access) = 0;

    /// Closes a namespace opened with open().
    virtual void close(NvsSessionId session) = 0;

    /// Starts the NVS storage of the board. It never erases the storage, so a
    /// storage that cannot be opened is reported, not repaired.
    [[nodiscard]] virtual EspResult<void> initialize() = 0;

    /// Reads an unsigned 8-bit value stored under the key.
    [[nodiscard]] virtual EspResult<std::uint8_t> getU8(NvsSessionId session,
                                                        const char* key) = 0;

    /// Reads the text stored under the key into the buffer, with its string
    /// terminator. Returns the bytes written, terminator included; a value
    /// longer than the buffer fails with kEspErrNvsInvalidLength.
    [[nodiscard]] virtual EspResult<std::size_t> getString(
        NvsSessionId session, const char* key, std::span<char> buffer) = 0;

    /// Stores an unsigned 8-bit value under the key, not yet committed.
    [[nodiscard]] virtual EspResult<void> setU8(NvsSessionId session,
                                                const char* key,
                                                std::uint8_t value) = 0;

    /// Reads the blob stored under the key into the buffer. Returns the bytes
    /// written; a blob longer than the buffer fails with
    /// kEspErrNvsInvalidLength.
    [[nodiscard]] virtual EspResult<std::size_t> getBlob(
        NvsSessionId session, const char* key,
        std::span<std::uint8_t> buffer) = 0;

    /// Stores a blob under the key, not yet committed.
    [[nodiscard]] virtual EspResult<void> setBlob(
        NvsSessionId session, const char* key,
        std::span<const std::uint8_t> bytes) = 0;

    /// Removes one key of the namespace, not yet committed. It removes no
    /// namespace and no partition; a missing key fails with
    /// kEspErrNvsNotFound.
    [[nodiscard]] virtual EspResult<void> eraseKey(NvsSessionId session,
                                                   const char* key) = 0;

    /// Makes the stored values of the namespace durable.
    [[nodiscard]] virtual EspResult<void> commit(NvsSessionId session) = 0;
};

}  // namespace boot_shell
