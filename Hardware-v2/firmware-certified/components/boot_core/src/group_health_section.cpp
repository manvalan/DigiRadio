// uses-cert: stamp-file GOLD E1B5-F3A8-FC4D-491A
/// @file
/// Composition of the parts of a health section within their shares.

#include "boot/group_health_section.hpp"

#include <algorithm>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

namespace {

/// Bytes of the two braces of an object.
constexpr std::size_t kBraceBytes =
    sizeof(kJsonObjectOpen) - 1 + sizeof(kJsonObjectClose) - 1;

/// The share of a part: the planned one, or an equal share of the group.
// uses-cert: stamp GOLD 7E93-3AA0-29E2-A447
std::size_t quotaOf(std::string_view name, std::size_t partCount)
{
    const auto planned =
        std::ranges::find(kHealthPartQuotas, name, &HealthPartQuota::name);
    if (planned != kHealthPartQuotas.end()) {
        return planned->bytes;
    }
    const std::size_t separators = partCount - 1;
    return (kMaxHealthSectionBytes - kBraceBytes - separators) / partCount;
}

/// Whether the shares of the parts and their commas fit in one section.
// uses-cert: stamp GOLD EDFB-713C-B3FC-2CE4
bool sharesFit(std::span<const IHealthSection* const> parts)
{
    std::size_t total = kBraceBytes;
    for (const IHealthSection* part : parts) {
        total += quotaOf(part->name().text(), parts.size()) + 1;
    }
    return parts.empty() || total - 1 <= kMaxHealthSectionBytes;
}

/// The group's word for why a part is refused: it is missing or its name is
/// taken.
// uses-cert: stamp GOLD 6DF3-4C2A-E4CE-C6C4
GroupHealthError partError(HealthSectionError error)
{
    return error == HealthSectionError::MissingSection
               ? GroupHealthError::MissingSection
               : GroupHealthError::DuplicateName;
}

/// Checks the number of parts, each part and then their shares.
// uses-cert: stamp GOLD 6663-B5F8-6D3F-A0B9
std::expected<void, GroupHealthError> checkParts(
    std::span<const IHealthSection* const> parts)
{
    if (parts.size() > kMaxHealthParts) {
        return std::unexpected(GroupHealthError::TooMany);
    }
    for (std::size_t index = 0; index < parts.size(); ++index) {
        const auto checked =
            checkHealthSection(parts.first(index), parts[index]);
        if (!checked.has_value()) {
            return std::unexpected(partError(checked.error()));
        }
    }
    if (!sharesFit(parts)) {
        return std::unexpected(GroupHealthError::QuotaOverflow);
    }
    return {};
}

/// Writes the member of one part, keeping it within its share.
// uses-cert: stamp GOLD A3DC-477B-8982-2DB2
void addPart(JsonObjectBuilder& json, const IHealthSection& part,
             std::size_t partCount)
{
    const std::string_view name = part.name().text();
    const std::size_t label =
        quoteJsonText(name).size() + sizeof(kJsonNameSeparator) - 1;
    const std::size_t room = quotaOf(name, partCount) - label;
    json.addLiteral(name, healthValueOrNull(part, room));
}

}  // namespace

// uses-cert: stamp GOLD F6D5-B6A9-9D97-1065
GroupHealthSection::GroupHealthSection(SectionName name) noexcept
    : name_(name)
{
}

// uses-cert: stamp GOLD B31E-5FDE-7523-7807
std::expected<GroupHealthSection, GroupHealthError> GroupHealthSection::make(
    SectionName name, std::span<const IHealthSection* const> parts)
{
    const auto checked = checkParts(parts);
    if (!checked.has_value()) {
        return std::unexpected(checked.error());
    }
    GroupHealthSection group{name};
    std::ranges::copy(parts, group.parts_.begin());
    group.count_ = parts.size();
    return group;
}

// uses-cert: stamp GOLD B817-1DB3-E320-67D8
SectionName GroupHealthSection::name() const { return name_; }

// uses-cert: stamp GOLD C1E1-2257-1479-51E7
std::optional<SectionValue> GroupHealthSection::renderValue() const
{
    JsonObjectBuilder json;
    for (const IHealthSection* part : std::span(parts_).first(count_)) {
        addPart(json, *part, count_);
    }
    return sectionValueOrNone(json.str());
}

}  // namespace boot
