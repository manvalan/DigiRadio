// uses-cert: stamp-file GOLD E4B5-2564-8D21-F289
/// @file
/// The radio health handed to the health card as one of its sections.

#include "radio_health/radio_health_section.hpp"

#include "radio_health/health_member.hpp"
#include "radio_health/health_member_constants.hpp"

namespace radio_health {

// uses-cert: stamp GOLD 9F54-9938-0EA8-84AE
RadioHealthSection::RadioHealthSection(
    const radio::IRadioHealthSource& radio) noexcept
    : radio_(radio)
{
}

// uses-cert: stamp GOLD 6E1F-90B8-C8B9-054A
boot::SectionName RadioHealthSection::name() const
{
    return boot::SectionName::fixed(kRadioSectionName);
}

// uses-cert: stamp GOLD 783F-EFB2-6FE6-4F14
std::optional<boot::SectionValue> RadioHealthSection::renderValue() const
{
    return boot::sectionValueOrNone(renderRadioMember(radio_.health()));
}

}  // namespace radio_health
