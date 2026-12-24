// uses-cert: stamp-file GOLD 7826-AD1F-32DC-F1FD
/// @file
/// A read-only NVS namespace that closes itself when it goes out of scope.
#pragma once

#include <cstddef>
#include <span>

#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Reads the values of one NVS namespace that the caller has opened for
/// reading. Destruction closes the namespace, so every exit path releases it.
// uses-cert: stamp GOLD 252B-6580-334F-7581
class NvsReadOnlySession final {
public:
    /// Takes an open session of the namespace, which the destructor closes.
    NvsReadOnlySession(IEspNvsApi& nvs, NvsSessionId session) noexcept;

    /// Closes the namespace.
    ~NvsReadOnlySession();

    /// A session has one owner, so it cannot be copied.
    NvsReadOnlySession(const NvsReadOnlySession&) = delete;

    /// A session has one owner, so it cannot be assigned.
    NvsReadOnlySession& operator=(const NvsReadOnlySession&) = delete;

    /// Reads the text under the key into the buffer; returns the bytes
    /// written, terminator included.
    [[nodiscard]] EspResult<std::size_t> readText(
        const char* key, std::span<char> buffer) const;

private:
    IEspNvsApi& nvs_;
    NvsSessionId session_;
};

}  // namespace boot_shell
