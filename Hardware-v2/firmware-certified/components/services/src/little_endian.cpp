// uses-cert: stamp-file GOLD A7E5-C64A-77C9-C7B6
/// @file
/// Writing and reading of little-endian words.

#include "svc/little_endian.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "svc/tune_target_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 553C-37C5-294F-9C1A
void appendWord(std::vector<std::uint8_t>& out, std::uint32_t value)
{
    for (std::size_t index = 0; index < kWordBytes; ++index) {
        out.push_back(
            static_cast<std::uint8_t>(value >> (index * kByteBits)));
    }
}

// uses-cert: stamp GOLD 3EF1-EED2-9B74-BC78
std::uint32_t readWord(std::span<const std::uint8_t> bytes)
{
    std::uint32_t value = 0;
    for (std::size_t index = 0; index < kWordBytes; ++index) {
        value |= static_cast<std::uint32_t>(bytes[index])
                 << (index * kByteBits);
    }
    return value;
}

}  // namespace svc
