// uses-cert: stamp-file GOLD 2EF8-CE28-92D9-6A5A
/// @file
/// ESP-IDF implementation of the NVS text seam.
#pragma once

#include "boot_shell/esp_nvs_text_writer.hpp"

namespace boot_shell {

/// Forwards the store of a text to ESP-IDF. Compiled for the target only.
// uses-cert: stamp GOLD 57FE-D737-C4F3-FA54
class IdfNvsTextWriter final : public IEspNvsTextWriter {
public:
    /// Stores the text under the key, not yet committed.
    [[nodiscard]] EspResult<void> setString(NvsSessionId session,
                                            const char* key,
                                            const char* text) override;
};

}  // namespace boot_shell
