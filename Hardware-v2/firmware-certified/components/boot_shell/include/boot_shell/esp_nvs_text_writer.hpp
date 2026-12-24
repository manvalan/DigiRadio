// uses-cert: stamp-file GOLD DEAF-476C-9E35-9E63
/// @file
/// Seam over the ESP-IDF call that stores a text in NVS.
#pragma once

#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Stores a text in an open NVS namespace. It is kept apart from IEspNvsApi,
/// so only the writer of the safe network is given it.
// uses-cert: stamp GOLD 64C5-F92E-1408-59E1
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
