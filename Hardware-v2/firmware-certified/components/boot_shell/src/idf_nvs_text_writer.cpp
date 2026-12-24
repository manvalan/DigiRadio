// uses-cert: stamp-file GOLD 7419-E126-E164-386B
/// @file
/// The one ESP-IDF call of the NVS text seam.

#include "boot_shell/idf_nvs_text_writer.hpp"

#include "boot_shell/esp_result.hpp"
#include "nvs.h"

namespace boot_shell {

// uses-cert: stamp GOLD C1D8-DB98-B291-4C79
EspResult<void> IdfNvsTextWriter::setString(NvsSessionId session,
                                            const char* key, const char* text)
{
    return statusOf(nvs_set_str(session, key, text));
}

}  // namespace boot_shell
