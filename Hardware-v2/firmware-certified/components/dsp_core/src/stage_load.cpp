// uses-cert: stamp-file GOLD 8163-B7AE-47BD-DD29
/// @file
/// A stage written and read back.

#include "dsp/stage_load.hpp"

#include "dsp/cell_read.hpp"
#include "dsp/safeload.hpp"

namespace dsp {

namespace {

using Done = std::expected<void, DspError>;

/// ReadbackMismatch unless the cells from `cell` hold the words.
// uses-cert: stamp GOLD 0824-DB9E-FB6C-5FD8
Done verifyStage(IAdauBus& bus, std::uint16_t cell, const EqWords& words)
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

}  // namespace

// uses-cert: stamp GOLD 2870-9380-FCA7-FDD6
std::expected<void, DspError> loadStage(
    const StagePorts& ports, std::uint16_t cell, const EqWords& words)
{
    return planSafeload(cell, words)
        .and_then([&ports](const SafeloadPlan& plan) {
            return ports.writer.apply(plan);
        })
        .and_then([&ports, cell, &words] {
            return verifyStage(ports.bus, cell, words);
        });
}

}  // namespace dsp
