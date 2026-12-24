// uses-cert: stamp-file GOLD 6749-A0CC-F140-2C55
/// @file
/// Fields of the "xtal" object.

#include "radio_health/xtal_member.hpp"

#include <utility>

#include "boot/json_writer.hpp"
#include "radio_health/xtal_member_constants.hpp"

namespace radio_health {

// uses-cert: stamp GOLD FF05-D8E4-7044-9398
std::string renderXtalMember(const radio::ResolvedCrystal& crystal)
{
    boot::JsonObjectBuilder json;
    const radio::PowerUpParams& values = crystal.params;
    json.addNumber(kHzField, values.crystal.value().value());
    json.addNumber(kIbiasField, values.bias.value());
    json.addNumber(kCtunField, values.trim.value());
    json.addText(kOriginField,
                 kOriginNames[std::to_underlying(crystal.origin)]);
    json.addText(kNvsField,
                 kRecordStateNames[std::to_underlying(crystal.nvs)]);
    json.addText(kEepromField,
                 kRecordStateNames[std::to_underlying(crystal.eeprom)]);
    return json.str();
}

}  // namespace radio_health
