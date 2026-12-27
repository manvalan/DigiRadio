// uses-cert: stamp-file GOLD 372E-4FF7-4C22-D992
/// @file
/// Health member of the DSP.

#include "dsp_ports/dsp_health_section.hpp"

#include "boot/json_writer.hpp"
#include "dsp/mixer_names.hpp"
#include "dsp_ports/dsp_health_constants.hpp"

#include <variant>

namespace dsp_ports {

namespace {

/// Says what the start holds back.
// uses-cert: stamp GOLD 88EB-0282-10D8-E833
void addHold(boot::JsonObjectBuilder& json, const dsp::StartHold& hold)
{
    if (const auto* input = std::get_if<dsp::MixerInput>(&hold)) {
        json.addText(kDspWithheldInputField, dsp::nameOf(*input));
    }
}

}  // namespace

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

// uses-cert: stamp GOLD 4B55-B247-8D32-4EFA
std::optional<boot::SectionValue> DspHealthSection::renderValue() const
{
    boot::JsonObjectBuilder json;
    const dsp::AudioSnapshot* snapshot = snapshot_.load();
    const auto playing = snapshot ? snapshot->sound() : std::nullopt;
    if (playing && playing->withheld) {
        addHold(json, playing->withheld->hold);
    }
    return boot::sectionValueOrNone(json.str());
}

}  // namespace dsp_ports
