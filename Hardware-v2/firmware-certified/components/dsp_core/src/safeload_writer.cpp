// uses-cert: stamp-file GOLD 595F-5943-9644-59A5
/// @file
/// Carries out safeload plans on the ADAU1452.

#include "dsp/safeload_writer.hpp"

#include <array>

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD A9B2-C7A6-0CFD-70E3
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

// uses-cert: stamp GOLD C7D9-C0BC-8FA1-4EAF
std::expected<void, DspError> SafeloadWriter::writeWord(
    std::uint16_t cell, std::int32_t value)
{
    const std::array words{value};
    return planSafeload(cell, words).and_then(
        [this](const SafeloadPlan& plan) { return apply(plan); });
}

// uses-cert: stamp GOLD 0268-3110-A4D1-C797
std::expected<void, DspError> SafeloadWriter::writeStereo(
    const StereoCells& cells, std::int32_t value)
{
    return writeWord(cells.left, value).and_then(
        [this, &cells, value] { return writeWord(cells.right, value); });
}

}  // namespace dsp
