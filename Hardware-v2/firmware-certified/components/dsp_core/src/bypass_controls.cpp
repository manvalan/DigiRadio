// uses-cert: stamp-file GOLD B5E1-96CA-E119-4454
/// @file
/// Puts the bass and the spread sections of program v6 in or out.

#include "dsp/bypass_controls.hpp"

#include "dsp/bypass_constants.hpp"
#include "dsp/cell_map_v6_program_bus_constants.hpp"

namespace dsp::mixer {

// uses-cert: stamp GOLD 7EB6-6C49-5435-1AD5
std::expected<void, DspError> BypassControls::set(
    BypassSection section, SectionState state)
{
    const CellAddress cell = section == BypassSection::Bass
        ? v6::kCellBypassBass
        : v6::kCellBypassSpread;
    const ParamWord word =
        state == SectionState::Active ? kSectionIn : kSectionLeftOut;
    return writer_.writeWord(addressOf(cell), word.value());
}

}  // namespace dsp::mixer
