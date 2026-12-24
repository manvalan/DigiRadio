// uses-cert: stamp-file GOLD FC3A-AEB0-59B8-6DC6
/// @file
/// Status line that the ESP-IDF server sends for each status code of the
/// boot path.
#pragma once

#include <cstdint>
#include <string_view>

namespace boot_shell {

/// Status line, such as "409 Conflict", for the code. A code the boot path
/// does not use is answered as an internal error.
[[nodiscard]] std::string_view statusLineOf(std::uint16_t statusCode) noexcept;

}  // namespace boot_shell
