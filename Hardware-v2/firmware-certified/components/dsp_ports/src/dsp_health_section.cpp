// uses-cert: stamp-file GOLD FE12-3B80-5254-6D0D
/// @file
/// Health member of the DSP.

#include "dsp_ports/dsp_health_section.hpp"

#include "boot/json_writer.hpp"
#include "dsp/mixer_names.hpp"
#include "dsp_ports/dsp_health_constants.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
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

/// The longest time of each kind, in milliseconds, none above the cap.
// uses-cert: stamp GOLD 964A-7494-2B8D-4074
std::string longestTimes(const dsp::LongestCommands& longest)
{
    boot::JsonObjectBuilder json;
    for (std::size_t at = 0; at < kDspLongestKeys.size(); ++at) {
        const auto took =
            longest.of(static_cast<dsp::CommandKind>(at)).value();
        json.addNumber(kDspLongestKeys.at(at), static_cast<std::uint64_t>(
            std::min(took, kDspLongestCapMs)));
    }
    return json.str();
}

/// Says the command times and what the start holds back.
// uses-cert: stamp GOLD 358A-192D-6482-CFEE
void addSound(boot::JsonObjectBuilder& json,
    const dsp::AudioSnapshot& snapshot)
{
    json.addLiteral(kDspLongestField, longestTimes(snapshot.longest()));
    const auto playing = snapshot.sound();
    if (playing && playing->withheld) {
        addHold(json, playing->withheld->hold);
    }
}

}  // namespace

// uses-cert: stamp GOLD 9B22-E1E7-898C-AB16
void DspHealthSection::bind(const dsp::AudioSnapshot& snapshot) noexcept
{
    snapshot_.store(&snapshot);
}

// uses-cert: stamp GOLD 9DAC-0625-745F-2508
boot::SectionName DspHealthSection::name() const
{
    return boot::SectionName::fixed(kDspSectionName);
}

// uses-cert: stamp GOLD 9A47-5D8F-1FF9-497D
std::optional<boot::SectionValue> DspHealthSection::renderValue() const
{
    boot::JsonObjectBuilder json;
    if (const dsp::AudioSnapshot* snapshot = snapshot_.load()) {
        addSound(json, *snapshot);
    }
    return boot::sectionValueOrNone(json.str());
}

}  // namespace dsp_ports
