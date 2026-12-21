// uses-cert: stamp-file GOLD BC0C-3A52-AA96-46D2
/// @file
/// Fields of the "radio" object, in the order the card shows them.

#include "radio_health/health_member.hpp"

#include <cstdint>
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

/// Writes a number that may be negative.
// uses-cert: stamp GOLD C680-6482-5F5D-FB14
void addSigned(boot::JsonObjectBuilder& json, std::string_view name,
               std::int8_t value)
{
    json.addLiteral(name, std::to_string(value));
}

/// Writes the FM measure.
// uses-cert: stamp GOLD CC99-B938-17A1-B8D3
void addFm(boot::JsonObjectBuilder& json, const radio::FmSignal& fm)
{
    addSigned(json, kRssiField, fm.rssiDbuv);
    addSigned(json, kSnrField, fm.snrDb);
    json.addNumber(kFreqKhzField, fm.frequencyKhz);
}

/// Writes the measure that belongs to the band of the chip, if any.
// uses-cert: stamp GOLD 0486-E64B-9546-B97B
void addMeasure(boot::JsonObjectBuilder& json,
                const radio::RadioHealth& health)
{
    if (health.chip.band == radio::RadioBand::Fm && health.fm.has_value()) {
        addFm(json, *health.fm);
    }
}

}  // namespace

// uses-cert: stamp GOLD 67B4-2FB3-6802-F539
std::string renderRadioMember(const radio::RadioHealth& health)
{
    boot::JsonObjectBuilder json;
    json.addLiteral(kAnalogField,
                    health.analog ? boot::kJsonTrue : boot::kJsonFalse);
    if (health.analog) {
        addBoot(json, health.chip);
        addMeasure(json, health);
    }
    return json.str();
}

}  // namespace radio_health
