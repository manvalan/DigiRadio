// uses-cert: stamp-file GOLD 8F99-3737-747B-2166
/// @file
/// Read-only NVS session: the reads go to the seam, the close on exit.

#include "boot_shell/nvs_read_only_session.hpp"

#include <cstddef>
#include <span>

#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 135C-4B84-F9BE-A3C1
NvsReadOnlySession::NvsReadOnlySession(IEspNvsApi& nvs,
                                       NvsSessionId session) noexcept
    : nvs_(nvs), session_(session)
{
}

// uses-cert: stamp GOLD CB84-E5E9-ECF6-BD3F
NvsReadOnlySession::~NvsReadOnlySession()
{
    nvs_.close(session_);
}

// uses-cert: stamp GOLD E02D-DDC3-C645-A14C
EspResult<std::size_t> NvsReadOnlySession::readText(
    const char* key, std::span<char> buffer) const
{
    return nvs_.getString(session_, key, buffer);
}

}  // namespace boot_shell
