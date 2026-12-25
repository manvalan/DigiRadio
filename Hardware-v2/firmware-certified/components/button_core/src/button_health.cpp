// uses-cert: stamp-file GOLD 89F9-334E-2B4F-67D3
/// @file
/// The JSON of the button.
#include "button/button_health.hpp"

#include <cstdint>

#include "boot/json_writer.hpp"
#include "button/button_words.hpp"
#include "button/button_constants.hpp"

namespace button {

// uses-cert: stamp GOLD ED22-60FA-C929-2208
void ButtonHealth::bind(const IButtonReport& report) noexcept
{
    report_.store(&report);
}

// uses-cert: stamp GOLD F47F-CB2C-5B39-2DD1
boot::SectionName ButtonHealth::name() const
{
    return boot::SectionName::fixed(kButtonSectionName);
}

// uses-cert: stamp GOLD 96BF-936F-5C21-4278
std::optional<boot::SectionValue> ButtonHealth::renderValue() const
{
    const IButtonReport* report = report_.load();
    if (report == nullptr) {
        return std::nullopt;
    }
    boot::JsonObjectBuilder json;
    json.addText(kLastToggleField, wordOf(report->lastOutcome()));
    json.addNumber(kOverflowsField,
                   static_cast<std::uint64_t>(report->overflows()));
    return boot::sectionValueOrNone(json.str());
}

}  // namespace button
