// uses-cert: stamp-file GOLD DDFB-881C-2CC9-77EB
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

/// Names of the states of the speaker, in the order of SpeakerListening.
constexpr auto kSpeakerNames = std::to_array<std::string_view>(
    {kJsonSpeakerUnknown, kJsonSpeakerNone, kJsonSpeakerLinked,
     kJsonSpeakerListening, kJsonSpeakerPaused});
static_assert(kSpeakerNames.size() ==
              std::to_underlying(SpeakerListening::Paused) + 1U);

/// Writes the state of the speaker and since when, null while unknown.
// uses-cert: stamp GOLD E105-078C-0949-326D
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

// uses-cert: stamp GOLD BFDE-BA91-C386-BF46
BtHealthSection::BtHealthSection(const BtStatusCell& status,
                                 const ISpeakerReading& speaker) noexcept
    : status_(status), speaker_(speaker)
{
}

// uses-cert: stamp GOLD 9927-595E-D7CB-39EA
SectionName BtHealthSection::name() const
{
    return SectionName::fixed(kJsonBtField);
}

// uses-cert: stamp GOLD 525B-486D-F8D4-9F9B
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
