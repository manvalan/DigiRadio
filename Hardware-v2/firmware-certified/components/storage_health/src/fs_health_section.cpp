// uses-cert: stamp-file GOLD 39E6-5059-1331-2662
/// @file
/// Fields of the "fs" object, in the order the card shows them.
#include "storage_health/fs_health_section.hpp"

#include <cstdint>
#include <utility>

#include "boot/json_writer.hpp"
#include "storage_health/fs_health_constants.hpp"

namespace storage_health {
namespace {

/// The ID as six hexadecimal digits.
// uses-cert: stamp GOLD 9B47-8F6D-29FD-3D51
std::string hexOf(const storage::JedecId& id)
{
    std::string text;
    for (const std::uint8_t byte : {id.manufacturer, id.type, id.capacity}) {
        text += kHexDigits[byte >> kHexBits];
        text += kHexDigits[byte & kHexMask];
    }
    return text;
}

/// Writes the ID read from U3, or null.
// uses-cert: stamp GOLD 08FB-7D2D-A3BE-5CEB
void addId(boot::JsonObjectBuilder& json, const storage::FsDiag& diag)
{
    if (diag.readId) {
        json.addText(kU3Field, hexOf(*diag.readId));
    } else {
        json.addLiteral(kU3Field, kNull);
    }
}

/// Writes the room of the volume, or nulls.
// uses-cert: stamp GOLD 7D08-014B-87F0-7E53
void addRoom(boot::JsonObjectBuilder& json,
             const std::optional<storage::FsUsage>& usage)
{
    if (!usage) {
        json.addLiteral(kTotalField, kNull);
        json.addLiteral(kUsedField, kNull);
        return;
    }
    json.addNumber(kTotalField,
                   static_cast<std::uint64_t>(usage->total().value()));
    json.addNumber(kUsedField,
                   static_cast<std::uint64_t>(usage->used().value()));
}

/// Writes a measure in its own unit, or null when it was not taken.
template <typename Measure>
// uses-cert: stamp GOLD 6C07-50E1-A078-DEEA
void addMeasure(boot::JsonObjectBuilder& json, std::string_view name,
                const std::optional<Measure>& value)
{
    if (value) {
        json.addNumber(name, static_cast<std::uint64_t>(value->value()));
    } else {
        json.addLiteral(name, kNull);
    }
}

/// Writes the durations.
// uses-cert: stamp GOLD 6591-ACE8-833C-9FD8
void addTimings(boot::JsonObjectBuilder& json,
                const storage::FsTimings& timings)
{
    addMeasure(json, kFormatMsField, timings.format);
    addMeasure(json, kBlockMaxMsField, timings.blockMax);
    addMeasure(json, kTailMsField, timings.tail);
    addMeasure(json, kMountMsField, timings.mount);
}

/// Writes the figures of the tasks.
// uses-cert: stamp GOLD FECD-FE10-7E95-8820
void addFigures(boot::JsonObjectBuilder& json, const FsTaskFigures& figures)
{
    addMeasure(json, kSilenceMsField, figures.silenceMax);
    addMeasure(json, kStackFsField, figures.stackFreeFs);
    addMeasure(json, kStackServicesField, figures.stackFreeServices);
}

}  // namespace

// uses-cert: stamp GOLD 89C2-8697-2B34-25E7
std::string renderFsMember(const storage::FsSnapshot& snapshot,
                           const FsTaskFigures& figures)
{
    boot::JsonObjectBuilder json;
    json.addText(kTargetField,
                 kTargetNames[std::to_underlying(snapshot.diag.target)]);
    json.addText(kStateField,
                 kStateNames[std::to_underlying(snapshot.state)]);
    json.addText(kReasonField,
                 kReasonNames[std::to_underlying(snapshot.diag.reason)]);
    addId(json, snapshot.diag);
    addRoom(json, snapshot.usage);
    addTimings(json, snapshot.timings);
    addFigures(json, figures);
    return json.str();
}

// uses-cert: stamp GOLD A40F-4D41-C1FA-9F17
boot::SectionName FsHealthSection::name() const
{
    return boot::SectionName::fixed(kSectionName);
}

// uses-cert: stamp GOLD BAB0-D998-2F26-650E
std::optional<boot::SectionValue> FsHealthSection::renderValue() const
{
    return boot::sectionValueOrNone(renderFsMember(source_.snapshot(), {}));
}

}  // namespace storage_health
