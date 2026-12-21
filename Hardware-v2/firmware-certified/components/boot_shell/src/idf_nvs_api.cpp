// uses-cert: stamp-file GOLD 79A8-9004-0103-9DA5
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

// uses-cert: stamp GOLD BB82-DF79-AA01-1A68
EspResult<void> IdfNvsApi::initialize()
{
    return statusOf(nvs_flash_init());
}

// uses-cert: stamp GOLD FDAD-B133-6FA7-2D22
EspResult<NvsSessionId> IdfNvsApi::open(const char* name, NvsAccess access)
{
    const auto mode = static_cast<std::uint8_t>(access);
    NvsSessionId session = 0;
    const EspCode code = nvs_open(name, static_cast<nvs_open_mode_t>(mode),
                                  &session);
    return valueOf(code, session);
}

// uses-cert: stamp GOLD F6EA-350B-F64C-F2BB
void IdfNvsApi::close(NvsSessionId session)
{
    nvs_close(session);
}

// uses-cert: stamp GOLD 32FD-4D1A-AAA2-D2C3
EspResult<std::uint8_t> IdfNvsApi::getU8(NvsSessionId session,
                                         const char* key)
{
    std::uint8_t value = 0;
    const EspCode code = nvs_get_u8(session, key, &value);
    return valueOf(code, value);
}

// uses-cert: stamp GOLD EF4C-33EF-91F5-BFD1
EspResult<std::size_t> IdfNvsApi::getString(NvsSessionId session,
                                            const char* key,
                                            std::span<char> buffer)
{
    std::size_t bytes = buffer.size();
    const EspCode code = nvs_get_str(session, key, buffer.data(), &bytes);
    return valueOf(code, bytes);
}

// uses-cert: stamp GOLD DBF9-D886-00E2-15E8
EspResult<void> IdfNvsApi::setU8(NvsSessionId session, const char* key,
                                 std::uint8_t value)
{
    return statusOf(nvs_set_u8(session, key, value));
}

// uses-cert: stamp GOLD D5AE-909D-1106-0FF8
EspResult<std::size_t> IdfNvsApi::getBlob(NvsSessionId session,
                                          const char* key,
                                          std::span<std::uint8_t> buffer)
{
    std::size_t bytes = buffer.size();
    const EspCode code = nvs_get_blob(session, key, buffer.data(), &bytes);
    return valueOf(code, bytes);
}

// uses-cert: stamp GOLD E96E-6E0A-C84E-CA79
EspResult<void> IdfNvsApi::setBlob(NvsSessionId session, const char* key,
                                   std::span<const std::uint8_t> bytes)
{
    return statusOf(nvs_set_blob(session, key, bytes.data(), bytes.size()));
}

// uses-cert: stamp GOLD AD8F-BA86-C78D-EEBD
EspResult<void> IdfNvsApi::eraseKey(NvsSessionId session, const char* key)
{
    return statusOf(nvs_erase_key(session, key));
}

// uses-cert: stamp GOLD 6DF0-8B50-41C9-F718
EspResult<void> IdfNvsApi::commit(NvsSessionId session)
{
    return statusOf(nvs_commit(session));
}

}  // namespace boot_shell
