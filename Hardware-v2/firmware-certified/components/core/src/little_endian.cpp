// uses-cert: stamp-file GOLD 31B8-0C83-27AF-4510
/// @file
/// Little-endian numbers implementation: one byte per shift.
#include "core/little_endian.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "core/constants.hpp"

namespace core {

// uses-cert: stamp GOLD BFD7-249A-97CA-19D1
void appendU32Le(std::vector<std::uint8_t>& out, std::uint32_t value)
{
    for (std::size_t index = 0; index < kU32Bytes; ++index) {
        out.push_back(static_cast<std::uint8_t>(value >> (index * kByteBits)));
    }
}

// uses-cert: stamp GOLD 1FDC-3256-1D38-4293
std::uint32_t readU32Le(std::span<const std::uint8_t> data,
                        std::size_t offset)
{
    const std::span<const std::uint8_t> bytes =
        data.subspan(offset, kU32Bytes);
    std::uint32_t value = 0;
    for (std::size_t index = 0; index < bytes.size(); ++index) {
        value |= static_cast<std::uint32_t>(bytes[index])
                 << (index * kByteBits);
    }
    return value;
}

}  // namespace core
