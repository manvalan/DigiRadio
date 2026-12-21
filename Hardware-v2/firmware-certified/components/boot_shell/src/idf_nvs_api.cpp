// uses-cert: stamp-file GOLD 0D67-28AB-E93B-0593
/// @file
/// ESP-IDF forwarders of the NVS seam. Each method is one ESP-IDF call.

#include "boot_shell/idf_nvs_api.hpp"

#include <cstdint>

#include "boot_shell/esp_result.hpp"
#include "nvs.h"

namespace boot_shell {

// uses-cert: stamp GOLD F092-24D4-7982-1355
EspResult<NvsSessionId> IdfNvsApi::open(const char* name, NvsAccess access)
{
    const auto mode = static_cast<std::uint8_t>(access);
    NvsSessionId session = 0;
    const EspCode code = nvs_open(name, static_cast<nvs_open_mode_t>(mode),
                                  &session);
    return valueOf(code, session);
}

// uses-cert: stamp GOLD 73C7-375C-4CB6-F4D8
void IdfNvsApi::close(NvsSessionId session)
{
    nvs_close(session);
}

// uses-cert: stamp GOLD 9DF4-4C3F-4667-A40D
EspResult<std::uint8_t> IdfNvsApi::getU8(NvsSessionId session,
                                         const char* key)
{
    std::uint8_t value = 0;
    const EspCode code = nvs_get_u8(session, key, &value);
    return valueOf(code, value);
}

// uses-cert: stamp GOLD C64B-4624-B3D1-8FEE
EspResult<void> IdfNvsApi::setU8(NvsSessionId session, const char* key,
                                 std::uint8_t value)
{
    return statusOf(nvs_set_u8(session, key, value));
}

// uses-cert: stamp GOLD B532-1EF8-46EB-78CA
EspResult<void> IdfNvsApi::commit(NvsSessionId session)
{
    return statusOf(nvs_commit(session));
}

}  // namespace boot_shell
