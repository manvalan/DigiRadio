// uses-cert: stamp-file GOLD 9100-39DD-B743-C79B
/// @file
/// Fields of the "fs" object, in the order the card shows them.
#include "storage_health/fs_health_section.hpp"

#include <algorithm>
#include <cstdint>
#include <utility>

#include "boot/json_writer.hpp"
#include "platform/platform_error_names.hpp"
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

/// Whole seconds from then to now, never below zero.
// uses-cert: stamp GOLD 410E-5810-9457-CF82
std::uint64_t secondsSince(core::Instant<core::ms> then,
                           core::Instant<core::ms> now)
{
    const auto elapsed = std::max(now - then, core::Delay<core::ms>{0});
    return static_cast<std::uint64_t>(
        core::truncateTo<core::s>(elapsed).value());
}

/// Writes the age of the last ID of U3, or null before the first.
// uses-cert: stamp GOLD CB01-8A79-3D54-CDA8
void addIdAge(boot::JsonObjectBuilder& json, const FsReadTimes& times)
{
    if (!times.idReadAt) {
        json.addLiteral(kIdAgeField, kNull);
        return;
    }
    json.addNumber(kIdAgeField, secondsSince(*times.idReadAt, times.now));
}

/// Writes a whole number of blocks, or null before the first one.
// uses-cert: stamp GOLD E4FE-C7EA-D72E-0667
void addBlocks(boot::JsonObjectBuilder& json,
               const std::optional<storage::FormatProgress>& progress)
{
    if (!progress) {
        json.addLiteral(kDoneField, kNull);
        json.addLiteral(kBlocksField, kNull);
        return;
    }
    json.addNumber(kDoneField, progress->done());
    json.addNumber(kBlocksField, progress->total());
}

/// The running format as a JSON object: blocks and seconds so far.
// uses-cert: stamp GOLD B4EC-9A63-721B-532D
std::string formatOf(const storage::FormatReport& report,
                     core::Instant<core::ms> now)
{
    boot::JsonObjectBuilder json;
    addBlocks(json, report.progress);
    json.addNumber(kElapsedField, secondsSince(*report.startedAt, now));
    return json.str();
}

/// Writes why the last failed format failed, or null.
// uses-cert: stamp GOLD CB9B-068D-BDA4-BABD
void addFormatError(boot::JsonObjectBuilder& json,
                    const std::optional<platform::PlatformError>& error)
{
    if (!error) {
        json.addLiteral(kFormatErrorField, kNull);
        return;
    }
    json.addText(kFormatErrorField,
                 platform::kPlatformErrorNames[std::to_underlying(*error)]);
}

/// Writes the format that runs, or null when none does.
// uses-cert: stamp GOLD F9ED-96BE-3C9F-C240
void addFormat(boot::JsonObjectBuilder& json,
               const storage::FsSnapshot& snapshot,
               core::Instant<core::ms> now)
{
    if (snapshot.state != storage::FsState::Formatting ||
        !snapshot.format.startedAt) {
        json.addLiteral(kFormatField, kNull);
        return;
    }
    json.addLiteral(kFormatField, formatOf(snapshot.format, now));
}

}  // namespace

// uses-cert: stamp GOLD 1D5F-4BE0-83C1-6C1E
std::string renderFsMember(const storage::FsSnapshot& snapshot,
                           const FsReadTimes& times)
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
    addFormat(json, snapshot, times.now);
    addFormatError(json, snapshot.formatError);
    addIdAge(json, times);
    return json.str();
}

// uses-cert: stamp GOLD 6898-D783-C4D0-5454
boot::SectionName FsHealthSection::name() const
{
    return boot::SectionName::fixed(kSectionName);
}

// uses-cert: stamp GOLD 1B85-9957-75A9-DC1C
std::optional<boot::SectionValue> FsHealthSection::renderValue() const
{
    return boot::sectionValueOrNone(
        renderFsMember(source_.snapshot(), {.now = clock_.now()}));
}

}  // namespace storage_health
