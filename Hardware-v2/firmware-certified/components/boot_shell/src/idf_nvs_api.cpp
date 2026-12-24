// uses-cert: stamp-file GOLD 92B5-8DDB-D34D-1B68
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

// uses-cert: stamp GOLD 661F-4ADB-9945-EC4D
EspResult<void> IdfNvsApi::initialize()
{
    return statusOf(nvs_flash_init());
}

// uses-cert: stamp GOLD 2199-69B8-663A-F375
EspResult<NvsSessionId> IdfNvsApi::open(const char* name, NvsAccess access)
{
    const auto mode = static_cast<std::uint8_t>(access);
    NvsSessionId session = 0;
    const EspCode code = nvs_open(name, static_cast<nvs_open_mode_t>(mode),
                                  &session);
    return valueOf(code, session);
}

// uses-cert: stamp GOLD 4E08-A396-5DE8-CFB4
void IdfNvsApi::close(NvsSessionId session)
{
    nvs_close(session);
}

// uses-cert: stamp GOLD 403A-2AC6-4D73-DEB1
EspResult<std::uint8_t> IdfNvsApi::getU8(NvsSessionId session,
                                         const char* key)
{
    std::uint8_t value = 0;
    const EspCode code = nvs_get_u8(session, key, &value);
    return valueOf(code, value);
}

// uses-cert: stamp GOLD ED66-5B77-3AF2-C669
EspResult<std::size_t> IdfNvsApi::getString(NvsSessionId session,
                                            const char* key,
                                            std::span<char> buffer)
{
    std::size_t bytes = buffer.size();
    const EspCode code = nvs_get_str(session, key, buffer.data(), &bytes);
    return valueOf(code, bytes);
}

// uses-cert: stamp GOLD E5A9-8A7A-9EF3-CAC6
EspResult<void> IdfNvsApi::setU8(NvsSessionId session, const char* key,
                                 std::uint8_t value)
{
    return statusOf(nvs_set_u8(session, key, value));
}

// uses-cert: stamp GOLD FDFD-5024-DDD7-C6A4
EspResult<std::size_t> IdfNvsApi::getBlob(NvsSessionId session,
                                          const char* key,
                                          std::span<std::uint8_t> buffer)
{
    std::size_t bytes = buffer.size();
    const EspCode code = nvs_get_blob(session, key, buffer.data(), &bytes);
    return valueOf(code, bytes);
}

// uses-cert: stamp GOLD B686-7028-7681-F6A5
EspResult<void> IdfNvsApi::setBlob(NvsSessionId session, const char* key,
                                   std::span<const std::uint8_t> bytes)
{
    return statusOf(nvs_set_blob(session, key, bytes.data(), bytes.size()));
}

// uses-cert: stamp GOLD 52B9-A0B5-EC46-179A
EspResult<void> IdfNvsApi::eraseKey(NvsSessionId session, const char* key)
{
    return statusOf(nvs_erase_key(session, key));
}

// uses-cert: stamp GOLD B769-FA83-4AC8-9BBD
EspResult<void> IdfNvsApi::commit(NvsSessionId session)
{
    return statusOf(nvs_commit(session));
}

}  // namespace boot_shell
