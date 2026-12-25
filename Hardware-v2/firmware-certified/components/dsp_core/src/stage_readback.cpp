// uses-cert: stamp-file GOLD C98B-08E6-B732-8C42
/// @file
/// The words of a stage against its cells.

#include "dsp/stage_readback.hpp"

#include "dsp/cell_read.hpp"

namespace dsp {

// uses-cert: stamp GOLD 8A6D-C435-EA90-DBC8
std::expected<void, DspError> verifyStage(
    IAdauBus& bus, std::uint16_t cell, const EqWords& words)
{
    for (const std::int32_t word : words) {
        const auto held = readCellWord(bus, cell++);
        if (!held) {
            return std::unexpected(held.error());
        }
        if (*held != word) {
            return std::unexpected(DspError::ReadbackMismatch);
        }
    }
    return {};
}

}  // namespace dsp
