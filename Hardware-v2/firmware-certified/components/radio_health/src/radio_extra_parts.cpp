// uses-cert: stamp-file GOLD 0599-2EE9-DF01-10B8
/// @file
/// The store of the radio as a part of "radio_extra".

#include "radio_health/radio_extra_parts.hpp"

#include "radio_health/store_member.hpp"
#include "radio_health/store_member_constants.hpp"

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

}  // namespace radio_health
