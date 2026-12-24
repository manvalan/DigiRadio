// uses-cert: stamp-file GOLD F5EB-1123-0081-EBEA
/// @file
/// Health section of the Bluetooth module.

#include "boot/bt_health_section.hpp"

#include <array>
#include <utility>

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

/// Names of the states of the speaker, in the order of SpeakerListening.
constexpr auto kSpeakerNames = std::to_array<std::string_view>(
    {kJsonSpeakerUnknown, kJsonSpeakerNone, kJsonSpeakerLinked,
     kJsonSpeakerListening, kJsonSpeakerPaused});
static_assert(kSpeakerNames.size() ==
              std::to_underlying(SpeakerListening::Paused) + 1U);

/// Writes the state of the speaker and since when, null while unknown.
// uses-cert: stamp GOLD 7A68-E480-3FA5-13EA
void addSpeaker(JsonObjectBuilder& json, const SpeakerReading& speaker)
{
    json.addText(kJsonSpeakerField,
                 kSpeakerNames[std::to_underlying(speaker.state)]);
    if (speaker.state == SpeakerListening::Unknown) {
        json.addLiteral(kJsonSpeakerSinceField, kJsonNull);
        return;
    }
    json.addNumber(kJsonSpeakerSinceField,
                   static_cast<std::uint64_t>(
                       speaker.since.fromOrigin().value()));
}

}  // namespace

// uses-cert: stamp GOLD 9C41-DABF-E6A9-1932
BtHealthSection::BtHealthSection(const BtStatusCell& status,
                                 const ISpeakerReading& speaker) noexcept
    : status_(status), speaker_(speaker)
{
}

// uses-cert: stamp GOLD F301-C0D7-D5AF-DC58
SectionName BtHealthSection::name() const
{
    return SectionName::fixed(kJsonBtField);
}

// uses-cert: stamp GOLD 654E-FA1D-E032-2B67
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
    addSpeaker(json, speaker_.reading());
    return sectionValueOrNone(json.str());
}

}  // namespace boot
