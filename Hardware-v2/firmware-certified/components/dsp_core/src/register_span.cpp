// uses-cert: stamp-file GOLD FE59-0AF5-4657-805E
/// @file
/// Where a register sits inside the bytes of one write.

#include "dsp/register_span.hpp"

#include "dsp/dsp_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 9889-6EA6-B481-05A2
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
