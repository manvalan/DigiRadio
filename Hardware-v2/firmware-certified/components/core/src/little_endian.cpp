// uses-cert: stamp-file GOLD A272-5B57-F841-33E6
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

// uses-cert: stamp GOLD BC05-3BE2-9FD1-85CB
void appendU16Le(std::vector<std::uint8_t>& out, std::uint16_t value)
{
    out.push_back(static_cast<std::uint8_t>(value));
    out.push_back(static_cast<std::uint8_t>(value >> kByteBits));
}

// uses-cert: stamp GOLD C172-6E85-4549-A00C
std::uint16_t readU16Le(std::span<const std::uint8_t> data,
                        std::size_t offset)
{
    return static_cast<std::uint16_t>(data[offset] |
                                      (data[offset + 1] << kByteBits));
}

}  // namespace core
