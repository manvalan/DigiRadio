// uses-cert: stamp-file GOLD 80CE-544D-10D2-2789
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

}  // namespace

// uses-cert: stamp GOLD 2424-CC08-119A-4110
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

// uses-cert: stamp GOLD 701C-92B0-6BB0-08DE
std::string_view FsHealthSection::name() const
{
    return kSectionName;
}

// uses-cert: stamp GOLD 4D9A-78BE-0309-D1F5
std::optional<std::string> FsHealthSection::renderValue() const
{
    return renderFsMember(source_.snapshot());
}

}  // namespace storage_health
