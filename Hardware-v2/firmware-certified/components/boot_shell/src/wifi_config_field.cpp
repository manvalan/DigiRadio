// uses-cert: stamp-file GOLD C081-AEC4-C4B1-8307
/// @file
/// Copy of the Wi-Fi texts into the fixed fields of the driver settings.

#include "boot_shell/wifi_config_field.hpp"

#include <algorithm>
#include <cstddef>

namespace boot_shell {

// uses-cert: stamp GOLD 4BB4-787C-1AB0-D2EB
void fillWholeField(std::span<std::uint8_t> field,
                    std::string_view text) noexcept
{
    const std::size_t count = std::min(text.size(), field.size());
    std::ranges::copy(text.substr(0, count), field.begin());
    std::ranges::fill(field.subspan(count), 0);
}

// uses-cert: stamp GOLD 232D-049D-E41E-F9C5
void fillTerminatedField(std::span<std::uint8_t> field,
                         std::string_view text) noexcept
{
    if (field.empty()) {
        return;
    }
    fillWholeField(field.first(field.size() - 1), text);
    field.back() = 0;
}

}  // namespace boot_shell
