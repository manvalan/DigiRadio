// uses-cert: stamp-file GOLD 80F7-72BB-9C3C-0B53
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
// uses-cert: stamp GOLD E271-54C5-3C44-63FB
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
// uses-cert: stamp GOLD 3AD4-D3E2-17DB-F685
void addId(boot::JsonObjectBuilder& json, const storage::FsDiag& diag)
{
    if (diag.readId) {
        json.addText(kU3Field, hexOf(*diag.readId));
    } else {
        json.addLiteral(kU3Field, kNull);
    }
}

/// Writes the room of the volume, or nulls.
// uses-cert: stamp GOLD 2ECE-8EF4-C3C6-9A4F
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

}  // namespace

// uses-cert: stamp GOLD 0227-7B17-418E-DEE1
std::string renderFsMember(const storage::FsSnapshot& snapshot)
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
    return json.str();
}

// uses-cert: stamp GOLD FE0D-59CF-09F5-472E
boot::SectionName FsHealthSection::name() const
{
    return boot::SectionName::fixed(kSectionName);
}

// uses-cert: stamp GOLD 4A5C-36D9-7559-994F
std::optional<boot::SectionValue> FsHealthSection::renderValue() const
{
    return boot::sectionValueOrNone(renderFsMember(source_.snapshot()));
}

}  // namespace storage_health
