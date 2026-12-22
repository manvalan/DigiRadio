// uses-cert: stamp-file GOLD 9EDE-03FF-9C39-5358
/// @file
/// The radio health handed to the health card as one of its sections.

#include "radio_health/radio_health_section.hpp"

#include "radio_health/health_member.hpp"
#include "radio_health/health_member_constants.hpp"

namespace radio_health {

// uses-cert: stamp GOLD 1528-2F1C-1ADF-7750
RadioHealthSection::RadioHealthSection(
    const radio::IRadioHealthSource& radio) noexcept
    : radio_(radio)
{
}

// uses-cert: stamp GOLD 3C24-C17F-A704-3548
boot::SectionName RadioHealthSection::name() const
{
    return boot::SectionName::fixed(kRadioSectionName);
}

// uses-cert: stamp GOLD 2328-2E79-FEB3-19FA
std::optional<boot::SectionValue> RadioHealthSection::renderValue() const
{
    return boot::sectionValueOrNone(renderRadioMember(radio_.health()));
}

}  // namespace radio_health
