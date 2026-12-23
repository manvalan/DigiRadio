// uses-cert: stamp-file GOLD B943-B2F4-9461-3EDC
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
// uses-cert: stamp GOLD 5118-71F7-FC98-D2C2
void addStream(JsonObjectBuilder& json, const BtStreamReport& stream)
{
    addRate(json, kJsonI2sRateField, stream.format.i2s);
    addRate(json, kJsonA2dpRateField, stream.format.a2dp);
    addCodec(json, stream.format.codec);
    json.addLiteral(
        kJsonEarlyStreamField,
        stream.early == BtEarlyStream::Seen ? kJsonTrue : kJsonFalse);
    json.addNumber(kJsonDiscardedField, stream.discarded);
}

}  // namespace

// uses-cert: stamp GOLD 7FD6-7156-ABD5-F53D
BtHealthSection::BtHealthSection(const BtStatusCell& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD FC1C-2C04-1EBD-6C50
SectionName BtHealthSection::name() const
{
    return SectionName::fixed(kJsonBtField);
}

// uses-cert: stamp GOLD 1C61-F583-D794-DD1A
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
