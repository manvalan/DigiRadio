// uses-cert: stamp-file GOLD 33F2-897E-F5FB-A749
/// @file
/// Characters of a block.

#include "radio/rds_characters.hpp"

#include "radio/rds_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD F2C7-F23B-3862-65BE
std::array<std::byte, 2> charactersOf(RdsWord word) noexcept
{
    return {static_cast<std::byte>(word.value >> kRdsByteBits),
            static_cast<std::byte>(word.value)};
}

}  // namespace radio
