// uses-cert: stamp-file GOLD BB52-8FC9-AE96-7EB2
/// @file
/// Constant-time comparison: the differences of all bytes are folded in one
/// value that is looked at only at the end.

#include "ble_maint/constant_time.hpp"

#include <cstddef>

namespace ble_maint {

// uses-cert: stamp GOLD A773-25C2-0525-E576
bool constantTimeEqual(std::span<const std::uint8_t> first,
                       std::span<const std::uint8_t> second) noexcept
{
    if (first.size() != second.size()) {
        return false;
    }
    std::uint8_t difference = 0;
    for (std::size_t index = 0; index < first.size(); ++index) {
        difference |= static_cast<std::uint8_t>(first[index] ^ second[index]);
    }
    return difference == 0;
}

}  // namespace ble_maint
