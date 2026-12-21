// uses-cert: stamp-file GOLD CE48-1E4B-FCF3-C6D5
/// @file
/// Read-only NVS session: the reads go to the seam, the close on exit.

#include "boot_shell/nvs_read_only_session.hpp"

#include <cstddef>
#include <span>

#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD B4C3-F298-55E6-7DEF
NvsReadOnlySession::NvsReadOnlySession(IEspNvsApi& nvs,
                                       NvsSessionId session) noexcept
    : nvs_(nvs), session_(session)
{
}

// uses-cert: stamp GOLD 6D4B-4721-2BD5-F309
NvsReadOnlySession::~NvsReadOnlySession()
{
    nvs_.close(session_);
}

// uses-cert: stamp GOLD 0C0D-DB6A-7DC3-DF75
EspResult<std::size_t> NvsReadOnlySession::readText(
    const char* key, std::span<char> buffer) const
{
    return nvs_.getString(session_, key, buffer);
}

}  // namespace boot_shell
