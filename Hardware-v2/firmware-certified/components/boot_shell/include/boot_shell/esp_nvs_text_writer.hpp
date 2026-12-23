// uses-cert: stamp-file GOLD FB48-665D-56E7-4CD3
/// @file
/// Seam over the ESP-IDF call that stores a text in NVS.
#pragma once

#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Stores a text in an open NVS namespace. It is kept apart from IEspNvsApi,
/// so only the writer of the safe network is given it.
// uses-cert: stamp GOLD E434-A20C-4EED-15E3
class IEspNvsTextWriter {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspNvsTextWriter() = default;

    /// Stores the text, terminator included, under the key, not yet
    /// committed.
    [[nodiscard]] virtual EspResult<void> setString(NvsSessionId session,
                                                    const char* key,
                                                    const char* text) = 0;
};

}  // namespace boot_shell
