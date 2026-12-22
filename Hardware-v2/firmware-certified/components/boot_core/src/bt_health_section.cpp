// uses-cert: stamp-file GOLD 1D23-0B45-A147-CD73
/// @file
/// Health section of the Bluetooth module.

#include "boot/bt_health_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

// uses-cert: stamp GOLD 3599-8EB4-5972-8D4A
BtHealthSection::BtHealthSection(const BtStatusCell& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD 04B8-327E-6CEF-96B7
SectionName BtHealthSection::name() const
{
    return SectionName::fixed(kJsonBtField);
}

// uses-cert: stamp GOLD 587D-D950-276F-460D
std::optional<SectionValue> BtHealthSection::renderValue() const
{
    JsonObjectBuilder json;
    json.addText(kJsonStatusField, btStatusName(status_.get()));
    const std::string firmware = status_.firmware();
    if (!firmware.empty()) {
        json.addText(kJsonFwField, firmware);
    }
    return sectionValueOrNone(json.str());
}

}  // namespace boot
