// uses-cert: stamp-file GOLD CD12-E353-8C19-3EE7
/// @file
/// The one ESP-IDF call of the NVS text seam.

#include "boot_shell/idf_nvs_text_writer.hpp"

#include "boot_shell/esp_result.hpp"
#include "nvs.h"

namespace boot_shell {

// uses-cert: stamp GOLD E5B7-AC57-B27E-C224
EspResult<void> IdfNvsTextWriter::setString(NvsSessionId session,
                                            const char* key, const char* text)
{
    return statusOf(nvs_set_str(session, key, text));
}

}  // namespace boot_shell
