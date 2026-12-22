// uses-cert: stamp-file GOLD 92C9-5EAB-B6FB-E97F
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
// uses-cert: stamp GOLD 65AB-6BD0-43F3-6082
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
// uses-cert: stamp GOLD 5C19-CA53-7CD1-A810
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
// uses-cert: stamp GOLD EEE7-E19E-A4D3-BEDB
GroupHealthError partError(HealthSectionError error)
{
    return error == HealthSectionError::MissingSection
               ? GroupHealthError::MissingSection
               : GroupHealthError::DuplicateName;
}

/// Checks the number of parts, each part and then their shares.
// uses-cert: stamp GOLD AF8E-064B-AE55-8A2B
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
// uses-cert: stamp GOLD 30FD-183D-BFC8-7DC0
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

// uses-cert: stamp GOLD 2362-FA88-1FCA-0E1D
GroupHealthSection::GroupHealthSection(SectionName name) noexcept
    : name_(name)
{
}

// uses-cert: stamp GOLD 018C-D660-AEA3-E0C8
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

// uses-cert: stamp GOLD 4B51-20AC-764E-3729
SectionName GroupHealthSection::name() const { return name_; }

// uses-cert: stamp GOLD 986D-39D3-4148-ECD7
std::optional<SectionValue> GroupHealthSection::renderValue() const
{
    JsonObjectBuilder json;
    for (const IHealthSection* part : std::span(parts_).first(count_)) {
        addPart(json, *part, count_);
    }
    return sectionValueOrNone(json.str());
}

}  // namespace boot
