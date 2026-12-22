// uses-cert: stamp-file GOLD 418F-B1EA-8674-6C1E
/// @file
/// Health section of the Bluetooth module.

#include "boot/bt_health_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

// uses-cert: stamp GOLD 93F6-7E5E-EE96-23F6
BtHealthSection::BtHealthSection(const BtStatusCell& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD 2280-7501-F113-4DA7
SectionName BtHealthSection::name() const
{
    return SectionName::fixed(kJsonBtField);
}

// uses-cert: stamp GOLD 5BB5-D59B-0A72-1C84
std::optional<SectionValue> BtHealthSection::renderValue() const
{
    JsonObjectBuilder json;
    json.addText(kJsonStatusField, btStatusName(status_.get()));
    return sectionValueOrNone(json.str());
}

}  // namespace boot
