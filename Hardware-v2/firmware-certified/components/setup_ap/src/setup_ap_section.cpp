// uses-cert: stamp-file GOLD F189-C20E-5C03-B7E5
/// @file
/// Health member of the access point.

#include "setup_ap/setup_ap_section.hpp"

#include <utility>

#include "boot/json_writer.hpp"
#include "setup_ap/ap_health_constants.hpp"

namespace setup_ap {

// uses-cert: stamp GOLD 375A-5619-AF3A-7212
SetupApSection::SetupApSection(const ApStateCell& state) noexcept
    : state_(state)
{
}

// uses-cert: stamp GOLD FFDC-D710-F206-533C
boot::SectionName SetupApSection::name() const
{
    return boot::SectionName::fixed(kApSectionName);
}

// uses-cert: stamp GOLD 303F-34BB-BAC4-9693
std::optional<boot::SectionValue> SetupApSection::renderValue() const
{
    boot::JsonObjectBuilder json;
    json.addText(kApStateField,
                 kApStateWords[std::to_underlying(state_.state())]);
    json.addText(kApFaultField,
                 kApFaultWords[std::to_underlying(state_.fault())]);
    return boot::sectionValueOrNone(json.str());
}

}  // namespace setup_ap
