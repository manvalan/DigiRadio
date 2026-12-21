// uses-cert: stamp-file GOLD F74F-B4DA-075E-D8C0
/// @file
/// Fields of the "radio" object, in the order the card shows them.

#include "radio_health/health_member.hpp"

#include <utility>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "radio_health/health_member_constants.hpp"

namespace radio_health {

namespace {

/// Writes the band and the outcome of the last boot.
// uses-cert: stamp GOLD 41BE-1AE0-0481-8B2E
void addBoot(boot::JsonObjectBuilder& json, const radio::RadioBoot& chip)
{
    json.addText(kBandField, kBandNames[std::to_underlying(chip.band)]);
    json.addLiteral(kBootedField,
                    chip.booted ? boot::kJsonTrue : boot::kJsonFalse);
    json.addNumber(kBootMsField, chip.durationMs);
}

}  // namespace

// uses-cert: stamp GOLD 53CF-3C0A-F59A-8F61
std::string renderRadioMember(const radio::RadioHealth& health)
{
    boot::JsonObjectBuilder json;
    json.addLiteral(kAnalogField,
                    health.analog ? boot::kJsonTrue : boot::kJsonFalse);
    if (health.analog) {
        addBoot(json, health.chip);
    }
    return json.str();
}

}  // namespace radio_health
