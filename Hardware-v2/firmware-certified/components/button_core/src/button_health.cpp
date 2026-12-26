// uses-cert: stamp-file GOLD 3316-1809-F570-0A28
/// @file
/// The JSON of the button.
#include "button/button_health.hpp"

#include <cstdint>

#include "boot/json_constants.hpp"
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

// uses-cert: stamp GOLD 30B8-01C2-3AAD-D7EA
std::optional<boot::SectionValue> ButtonHealth::renderValue() const
{
    const IButtonReport* report = report_.load();
    if (report == nullptr) {
        return std::nullopt;
    }
    boot::JsonObjectBuilder json;
    json.addLiteral(kArmedField,
                    report->armed() ? boot::kJsonTrue : boot::kJsonFalse);
    json.addText(kLastToggleField, wordOf(report->lastOutcome()));
    json.addNumber(kOverflowsField,
                   static_cast<std::uint64_t>(report->overflows()));
    return boot::sectionValueOrNone(json.str());
}

}  // namespace button
