// uses-cert: stamp-file GOLD 1F2F-6444-F1A3-AE82
/// @file
/// ESP-IDF forwarders of the NVS seam. Each method is one ESP-IDF call.

#include "boot_shell/idf_nvs_api.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

#include "boot_shell/esp_result.hpp"
#include "nvs.h"
#include "nvs_flash.h"

namespace boot_shell {

// uses-cert: stamp GOLD 4B2E-56A1-D2FD-94A2
EspResult<void> IdfNvsApi::initialize()
{
    return statusOf(nvs_flash_init());
}

// uses-cert: stamp GOLD 2598-9960-BEF5-EEF7
EspResult<NvsSessionId> IdfNvsApi::open(const char* name, NvsAccess access)
{
    const auto mode = static_cast<std::uint8_t>(access);
    NvsSessionId session = 0;
    const EspCode code = nvs_open(name, static_cast<nvs_open_mode_t>(mode),
                                  &session);
    return valueOf(code, session);
}

// uses-cert: stamp GOLD AAF6-808C-5979-8A45
void IdfNvsApi::close(NvsSessionId session)
{
    nvs_close(session);
}

// uses-cert: stamp GOLD 430C-FC99-1443-1533
EspResult<std::uint8_t> IdfNvsApi::getU8(NvsSessionId session,
                                         const char* key)
{
    std::uint8_t value = 0;
    const EspCode code = nvs_get_u8(session, key, &value);
    return valueOf(code, value);
}

// uses-cert: stamp GOLD 4412-98F8-ED56-C4D2
EspResult<std::size_t> IdfNvsApi::getString(NvsSessionId session,
                                            const char* key,
                                            std::span<char> buffer)
{
    std::size_t bytes = buffer.size();
    const EspCode code = nvs_get_str(session, key, buffer.data(), &bytes);
    return valueOf(code, bytes);
}

// uses-cert: stamp GOLD 1A69-0D02-5168-5A38
EspResult<void> IdfNvsApi::setU8(NvsSessionId session, const char* key,
                                 std::uint8_t value)
{
    return statusOf(nvs_set_u8(session, key, value));
}

// uses-cert: stamp GOLD AF00-EFB4-D7B8-419B
EspResult<void> IdfNvsApi::commit(NvsSessionId session)
{
    return statusOf(nvs_commit(session));
}

}  // namespace boot_shell
