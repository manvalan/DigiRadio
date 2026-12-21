// uses-cert: stamp-file GOLD AB59-2D8B-052A-9953
/// @file
/// Where a register sits inside the bytes of one write.

#include "dsp/register_span.hpp"

#include "dsp/dsp_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 3D85-B648-127A-6252
std::optional<std::size_t> registerOffset(std::uint16_t first,
    std::span<const std::uint8_t> data, std::uint16_t target)
{
    if (first < kRegisterSpaceFirst || target < first) {
        return std::nullopt;
    }
    const std::size_t offset = (target - first) * kRegisterBytes;
    if (offset >= data.size()) {
        return std::nullopt;
    }
    return offset;
}

}  // namespace dsp
