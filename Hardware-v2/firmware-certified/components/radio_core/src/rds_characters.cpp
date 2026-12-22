// uses-cert: stamp-file GOLD EBCD-0DC8-CF54-87D8
/// @file
/// Characters of a block.

#include "radio/rds_characters.hpp"

#include "radio/rds_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 51D1-E3F1-94A9-8671
std::array<std::byte, 2> charactersOf(RdsWord word) noexcept
{
    return {static_cast<std::byte>(word.value >> kRdsByteBits),
            static_cast<std::byte>(word.value)};
}

}  // namespace radio
