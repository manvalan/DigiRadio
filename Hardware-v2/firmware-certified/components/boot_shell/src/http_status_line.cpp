// uses-cert: stamp-file GOLD 2A02-BAE5-8449-4AED
/// @file
/// Looks up the status line of a status code in the boot-path table.

#include "boot_shell/http_status_line.hpp"

#include <cstdint>
#include <string_view>

#include "boot_shell/http_status_lines.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 2189-3591-97F4-E983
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
