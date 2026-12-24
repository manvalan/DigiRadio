// uses-cert: stamp-file GOLD C24E-B512-F616-6C58
/// @file
/// Health member of the access point.

#include "setup_ap/setup_ap_section.hpp"

#include <utility>

#include "boot/json_writer.hpp"
#include "setup_ap/ap_health_constants.hpp"

namespace setup_ap {

// uses-cert: stamp GOLD 652E-D852-D9DF-34E9
SetupApSection::SetupApSection(const ApStateCell& state) noexcept
    : state_(state)
{
}

// uses-cert: stamp GOLD D3F9-174B-4EE3-0CF4
boot::SectionName SetupApSection::name() const
{
    return boot::SectionName::fixed(kApSectionName);
}

// uses-cert: stamp GOLD 77B8-931D-D43B-5670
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
