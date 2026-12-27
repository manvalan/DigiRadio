// uses-cert: stamp-file GOLD 37B0-8858-7F54-71FE
/// @file
/// The "slides" part.

#include "radio_health/slide_health_section.hpp"

#include <utility>

#include "boot/json_writer.hpp"
#include "radio_health/slide_health_constants.hpp"

namespace radio_health {

// uses-cert: stamp GOLD 4120-69A2-A5E4-5599
SlideHealthSection::SlideHealthSection(
    const radio::ISlideHealthSource& slides) noexcept
    : slides_(slides)
{
}

// uses-cert: stamp GOLD 9A39-5F59-9DE0-6D07
boot::SectionName SlideHealthSection::name() const
{
    return boot::SectionName::fixed(kSlidesPartName);
}

// uses-cert: stamp GOLD 9D0C-CCB5-7315-C61D
std::optional<boot::SectionValue> SlideHealthSection::renderValue() const
{
    const radio::SlideHealth health = slides_.slides();
    boot::JsonObjectBuilder json;
    json.addText(kSlidesMemoryField,
                 kSlideMemoryNames[std::to_underlying(health.memory)]);
    // A whole picture goes to the presenter, which shows it at once while
    // the DAB time is unknown: whole means shown.
    json.addNumber(kSlidesShownField, health.counters.completed);
    json.addNumber(kSlidesDroppedField, health.counters.discarded);
    return boot::sectionValueOrNone(json.str());
}

}  // namespace radio_health
