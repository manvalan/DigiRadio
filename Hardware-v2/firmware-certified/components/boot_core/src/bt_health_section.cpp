// uses-cert: stamp-file GOLD 5D7C-A2C4-50B5-6546
/// @file
/// Health section of the Bluetooth module.

#include "boot/bt_health_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

namespace {

/// Writes a rate, or null when it is not known.
// uses-cert: stamp GOLD 93A3-0C5E-8966-83AD
void addRate(JsonObjectBuilder& json, std::string_view name,
             const std::optional<SampleRate>& rate)
{
    if (!rate) {
        json.addLiteral(name, kJsonNull);
        return;
    }
    json.addNumber(name, rate->value());
}

/// Writes the codec by name, or null when it is not known.
// uses-cert: stamp GOLD B387-D0B5-8684-FD39
void addCodec(JsonObjectBuilder& json, const std::optional<A2dpCodec>& codec)
{
    if (!codec) {
        json.addLiteral(kJsonCodecField, kJsonNull);
        return;
    }
    json.addText(kJsonCodecField,
                 *codec == A2dpCodec::Sbc ? kJsonCodecSbc : kJsonCodecAac);
}

/// Writes what the module told of its audio stream.
// uses-cert: stamp GOLD C11A-B6DE-28CE-F762
void addStream(JsonObjectBuilder& json, const BtStreamReport& stream)
{
    addRate(json, kJsonI2sRateField, stream.format.i2s);
    addRate(json, kJsonA2dpRateField, stream.format.a2dp);
    addCodec(json, stream.format.codec);
    json.addLiteral(
        kJsonEarlyStreamField,
        stream.early == BtEarlyStream::Seen ? kJsonTrue : kJsonFalse);
}

}  // namespace

// uses-cert: stamp GOLD BDA7-B880-5296-CE82
BtHealthSection::BtHealthSection(const BtStatusCell& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD 1208-DB18-2F4B-B34F
SectionName BtHealthSection::name() const
{
    return SectionName::fixed(kJsonBtField);
}

// uses-cert: stamp GOLD 2911-A04C-676E-B4E4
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
    addStream(json, status_.stream());
    return sectionValueOrNone(json.str());
}

}  // namespace boot
