// uses-cert: stamp-file GOLD 7DD3-4E32-A33A-E74D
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
// uses-cert: stamp GOLD 0290-4F94-5ED9-F7E1
void addHold(boot::JsonObjectBuilder& json, const dsp::StartHold& hold)
{
    if (const auto* input = std::get_if<dsp::MixerInput>(&hold)) {
        json.addText(kDspWithheldInputField, dsp::nameOf(*input));
    } else {
        json.addText(kDspStartField, kDspSceneRefusedWord);
    }
}

}  // namespace

// uses-cert: stamp GOLD 1843-BFCD-E76F-1356
void DspHealthSection::bind(const dsp::AudioSnapshot& snapshot) noexcept
{
    snapshot_.store(&snapshot);
}

// uses-cert: stamp GOLD A947-6678-A576-877C
boot::SectionName DspHealthSection::name() const
{
    return boot::SectionName::fixed(kDspSectionName);
}

// uses-cert: stamp GOLD EE2C-4236-AE8F-1577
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
