// uses-cert: stamp-file GOLD 3259-72CB-A806-31F0
/// @file
/// Level trims of the inputs.

#include "dsp/source_trims.hpp"

#include <cstddef>

#include "dsp/fixed_point.hpp"
#include "dsp/path_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 76D5-EEC3-4E97-AFFC
std::expected<void, DspError> SourceTrims::set(const SetSourceTrim& wanted)
{
    const auto& cells = kTrimCells[static_cast<std::size_t>(wanted.input)];
    const StereoCells pair{
        addressOf(cells.front()), addressOf(cells.back())};
    return gainDbToFixed824(wanted.gain.decibels())
        .and_then([this, &pair](std::int32_t word) {
            return writer_.writeStereo(pair, word);
        });
}

}  // namespace dsp
