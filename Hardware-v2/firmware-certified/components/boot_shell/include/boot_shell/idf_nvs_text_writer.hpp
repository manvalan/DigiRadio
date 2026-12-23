// uses-cert: stamp-file GOLD 6D92-B766-00A3-C75D
/// @file
/// ESP-IDF implementation of the NVS text seam.
#pragma once

#include "boot_shell/esp_nvs_text_writer.hpp"

namespace boot_shell {

/// Forwards the store of a text to ESP-IDF. Compiled for the target only.
// uses-cert: stamp GOLD E09B-8E0B-2979-0D03
class IdfNvsTextWriter final : public IEspNvsTextWriter {
public:
    /// Stores the text under the key, not yet committed.
    [[nodiscard]] EspResult<void> setString(NvsSessionId session,
                                            const char* key,
                                            const char* text) override;
};

}  // namespace boot_shell
