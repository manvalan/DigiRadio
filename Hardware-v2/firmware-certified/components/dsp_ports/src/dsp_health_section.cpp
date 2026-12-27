// uses-cert: stamp-file GOLD 9A5D-F8F1-2F1A-83D1
/// @file
/// Health member of the DSP.

#include "dsp_ports/dsp_health_section.hpp"

#include "boot/json_writer.hpp"
#include "dsp/mixer_names.hpp"
#include "dsp_ports/dsp_health_constants.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD F55F-362C-248B-F947
void DspHealthSection::bind(const dsp::AudioSnapshot& snapshot) noexcept
{
    snapshot_.store(&snapshot);
}

// uses-cert: stamp GOLD 1643-77EC-E666-7391
boot::SectionName DspHealthSection::name() const
{
    return boot::SectionName::fixed(kDspSectionName);
}

// uses-cert: stamp GOLD F23F-1F41-6581-4378
std::optional<boot::SectionValue> DspHealthSection::renderValue() const
{
    boot::JsonObjectBuilder json;
    const dsp::AudioSnapshot* snapshot = snapshot_.load();
    const auto playing = snapshot ? snapshot->sound() : std::nullopt;
    if (playing && playing->withheld) {
        json.addText(kDspWithheldInputField,
                     dsp::nameOf(playing->withheld->input));
    }
    return boot::sectionValueOrNone(json.str());
}

}  // namespace dsp_ports
