// uses-cert: stamp-file GOLD 80B5-BD57-F4E4-52D4
/// @file
/// Health section of the Bluetooth module.

#include "boot/bt_health_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

// uses-cert: stamp GOLD 787E-3CAC-E40C-D6FE
BtHealthSection::BtHealthSection(const BtStatusCell& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD 9FA2-ECA5-05F3-FB88
SectionName BtHealthSection::name() const
{
    return SectionName::fixed(kJsonBtField);
}

// uses-cert: stamp GOLD 2F14-EC95-5D9D-26AB
std::optional<SectionValue> BtHealthSection::renderValue() const
{
    JsonObjectBuilder json;
    json.addText(kJsonStatusField, btStatusName(status_.get()));
    const std::string firmware = status_.firmware();
    if (!firmware.empty()) {
        json.addText(kJsonFwField, firmware);
    }
    const std::string before = status_.profileBefore();
    if (!before.empty()) {
        json.addText(kJsonProfileBeforeField, before);
    }
    return sectionValueOrNone(json.str());
}

}  // namespace boot
