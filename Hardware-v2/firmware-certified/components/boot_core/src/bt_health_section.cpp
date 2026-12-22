// uses-cert: stamp-file GOLD CD40-20CD-4E5E-7A0D
/// @file
/// Health section of the Bluetooth module.

#include "boot/bt_health_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

// uses-cert: stamp GOLD 2BBF-E97C-7C12-4EFF
BtHealthSection::BtHealthSection(const BtStatusCell& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD 82DA-F360-6467-9A89
SectionName BtHealthSection::name() const
{
    return SectionName::fixed(kJsonBtField);
}

// uses-cert: stamp GOLD 60B0-D490-026D-D4B0
std::optional<std::string> BtHealthSection::renderValue() const
{
    JsonObjectBuilder json;
    json.addText(kJsonStatusField, btStatusName(status_.get()));
    return json.str();
}

}  // namespace boot
