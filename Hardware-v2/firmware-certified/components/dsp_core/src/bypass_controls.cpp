// uses-cert: stamp-file GOLD 6306-4258-1C08-073D
/// @file
/// Puts the bass and the spread sections of program v6 in or out.

#include "dsp/bypass_controls.hpp"

#include "dsp/bypass_constants.hpp"
#include "dsp/cell_map_v6_program_bus_constants.hpp"

namespace dsp::mixer {

// uses-cert: stamp GOLD 87EB-7908-1286-0D1B
SectionState sectionFor(EnhanceLevel level) noexcept
{
    return level.percent() > 0 ? SectionState::Active
                               : SectionState::Bypassed;
}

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
