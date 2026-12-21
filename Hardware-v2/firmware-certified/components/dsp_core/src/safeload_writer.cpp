// uses-cert: stamp-file GOLD 966D-17A9-FD9C-AED2
/// @file
/// Carries out safeload plans on the ADAU1452.

#include "dsp/safeload_writer.hpp"

#include <array>

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 6B99-6AFA-D010-CAA6
std::expected<void, DspError> SafeloadWriter::apply(const SafeloadPlan& plan)
{
    for (const CellWrite& cell : plan.writes()) {
        const auto written = bus_.write(cell.address, cellBytes(cell.value));
        if (!written) {
            return written;
        }
    }
    delay_.waitMs(kSafeloadSettleMs);
    return {};
}

// uses-cert: stamp GOLD 4BCB-257F-3530-20FD
std::expected<void, DspError> SafeloadWriter::writeWord(
    std::uint16_t cell, std::int32_t value)
{
    const std::array words{value};
    return planSafeload(cell, words).and_then(
        [this](const SafeloadPlan& plan) { return apply(plan); });
}

// uses-cert: stamp GOLD B385-5F6A-922B-258B
std::expected<void, DspError> SafeloadWriter::writeStereo(
    const StereoCells& cells, std::int32_t value)
{
    return writeWord(cells.left, value).and_then(
        [this, &cells, value] { return writeWord(cells.right, value); });
}

}  // namespace dsp
