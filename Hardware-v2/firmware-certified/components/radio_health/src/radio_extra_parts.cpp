// uses-cert: stamp-file GOLD E523-7F20-A245-BB67
/// @file
/// The store and the crystal of the radio as parts of "radio_extra".

#include "radio_health/radio_extra_parts.hpp"

#include "radio_health/store_member.hpp"
#include "radio_health/store_member_constants.hpp"
#include "radio_health/xtal_member.hpp"
#include "radio_health/xtal_member_constants.hpp"

namespace radio_health {

// uses-cert: stamp GOLD 51EC-02D4-B7E6-FABD
StoreHealthSection::StoreHealthSection(
    const radio::IRadioHealthSource& radio) noexcept
    : radio_(radio)
{
}

// uses-cert: stamp GOLD 9B00-8621-B792-F620
boot::SectionName StoreHealthSection::name() const
{
    return boot::SectionName::fixed(kStoreField);
}

// uses-cert: stamp GOLD BE7A-8000-5311-3D4F
std::optional<boot::SectionValue> StoreHealthSection::renderValue() const
{
    const radio::RadioHealth health = radio_.health();
    if (!health.images.has_value()) {
        return std::nullopt;
    }
    return boot::sectionValueOrNone(renderStoreMember(*health.images));
}

// uses-cert: stamp GOLD 7580-CF1B-8FD5-AAAE
XtalHealthSection::XtalHealthSection(
    const radio::IRadioHealthSource& radio) noexcept
    : radio_(radio)
{
}

// uses-cert: stamp GOLD C47D-17DD-B289-3F53
boot::SectionName XtalHealthSection::name() const
{
    return boot::SectionName::fixed(kXtalField);
}

// uses-cert: stamp GOLD 4F49-FE7F-B5A0-4B38
std::optional<boot::SectionValue> XtalHealthSection::renderValue() const
{
    const radio::RadioHealth health = radio_.health();
    if (!health.crystal.has_value()) {
        return std::nullopt;
    }
    return boot::sectionValueOrNone(renderXtalMember(*health.crystal));
}

}  // namespace radio_health
