// uses-cert: stamp-file GOLD F0E7-4AE9-0267-7063
/// @file
/// Health section of the Bluetooth module.

#include "boot/bt_health_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

namespace {

/// Writes a rate, or null when it is not known.
// uses-cert: stamp GOLD 4C1A-329A-13FB-C9DF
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
// uses-cert: stamp GOLD 9054-7D4D-393E-16F8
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
// uses-cert: stamp GOLD 54C3-C2CC-3406-6A3B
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

// uses-cert: stamp GOLD BFE3-B0C9-DA5B-1BF7
BtHealthSection::BtHealthSection(const BtStatusCell& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD 4900-FF8E-1D37-C61B
SectionName BtHealthSection::name() const
{
    return SectionName::fixed(kJsonBtField);
}

// uses-cert: stamp GOLD B637-0FE7-BBFC-561D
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
