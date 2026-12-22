// uses-cert: stamp-file GOLD 4608-FAF5-00CE-4E01
/// @file
/// The radio health handed to the health card as one of its sections.

#include "radio_health/radio_health_section.hpp"

#include "radio_health/health_member.hpp"
#include "radio_health/health_member_constants.hpp"

namespace radio_health {

// uses-cert: stamp GOLD 0AB2-4EDC-71EE-CB65
RadioHealthSection::RadioHealthSection(
    const radio::IRadioHealthSource& radio) noexcept
    : radio_(radio)
{
}

// uses-cert: stamp GOLD CF4D-FF4E-4512-5412
boot::SectionName RadioHealthSection::name() const
{
    return boot::SectionName::fixed(kRadioSectionName);
}

// uses-cert: stamp GOLD 42D0-D4C3-FA5E-DAB2
std::optional<std::string> RadioHealthSection::renderValue() const
{
    return renderRadioMember(radio_.health());
}

}  // namespace radio_health
