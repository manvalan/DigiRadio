// uses-cert: stamp-file GOLD 0BA6-B83E-9372-41F9
/// @file
/// Looks up the status line of a status code in the boot-path table.

#include "boot_shell/http_status_line.hpp"

#include <cstdint>
#include <string_view>

#include "boot_shell/http_status_lines.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 4128-B6BC-60F0-A4EF
std::string_view statusLineOf(std::uint16_t statusCode) noexcept
{
    for (const StatusLineEntry& entry : kStatusLines) {
        if (entry.code == statusCode) {
            return entry.line;
        }
    }
    return kUnknownStatusLine;
}

}  // namespace boot_shell
