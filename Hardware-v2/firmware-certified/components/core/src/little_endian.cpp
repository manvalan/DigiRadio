// uses-cert: stamp-file GOLD 269E-323A-9253-DA02
/// @file
/// Little-endian numbers implementation: one byte per shift.
#include "core/little_endian.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "core/constants.hpp"

namespace core {

// uses-cert: stamp GOLD 1383-23F8-CABC-9A64
void appendU32Le(std::vector<std::uint8_t>& out, std::uint32_t value)
{
    for (std::size_t index = 0; index < kU32Bytes; ++index) {
        out.push_back(static_cast<std::uint8_t>(value >> (index * kByteBits)));
    }
}

// uses-cert: stamp GOLD 6B5E-8AFE-20F1-6CFB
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
