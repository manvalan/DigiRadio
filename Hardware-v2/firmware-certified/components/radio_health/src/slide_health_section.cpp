// uses-cert: stamp-file GOLD 9200-EF5E-1409-1F7F
/// @file
/// The "radio_slides" section.

#include "radio_health/slide_health_section.hpp"

#include <utility>

#include "boot/json_writer.hpp"
#include "radio_health/slide_health_constants.hpp"

namespace radio_health {

// uses-cert: stamp GOLD F2F9-02C8-A49C-3347
SlideHealthSection::SlideHealthSection(
    const radio::ISlideHealthSource& slides) noexcept
    : slides_(slides)
{
}

// uses-cert: stamp GOLD 08AB-D4EA-5412-F232
boot::SectionName SlideHealthSection::name() const
{
    return boot::SectionName::fixed(kSlidesSectionName);
}

// uses-cert: stamp GOLD F5AF-B5F5-1C94-5ADD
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
