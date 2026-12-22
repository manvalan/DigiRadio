// uses-cert: stamp-file GOLD DEA1-E181-B02E-38F4
/// @file
/// Health section of the Bluetooth module.

#include "boot/bt_health_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

// uses-cert: stamp GOLD 2DB4-2916-5248-16DF
BtHealthSection::BtHealthSection(const BtStatusCell& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD 3700-92DC-D8ED-145D
std::string_view BtHealthSection::name() const
{
    return kJsonBtField;
}

// uses-cert: stamp GOLD 8B41-4B8B-2DCB-34D7
std::optional<std::string> BtHealthSection::renderValue() const
{
    JsonObjectBuilder json;
    json.addText(kJsonStatusField, btStatusName(status_.get()));
    return json.str();
}

}  // namespace boot
