// uses-cert: stamp-file GOLD D72B-CE23-A593-C822
/// @file
/// The radio health handed to the health card as one of its sections.

#include "radio_health/radio_health_section.hpp"

#include "radio_health/health_member.hpp"
#include "radio_health/health_member_constants.hpp"

namespace radio_health {

// uses-cert: stamp GOLD DF55-77D6-821D-471D
RadioHealthSection::RadioHealthSection(
    const radio::IRadioHealthSource& radio) noexcept
    : radio_(radio)
{
}

// uses-cert: stamp GOLD 8ABC-CC18-61A7-82CF
std::string_view RadioHealthSection::name() const
{
    return kRadioSectionName;
}

// uses-cert: stamp GOLD 086C-9FC5-5853-4D38
std::optional<std::string> RadioHealthSection::renderValue() const
{
    return renderRadioMember(radio_.health());
}

}  // namespace radio_health
