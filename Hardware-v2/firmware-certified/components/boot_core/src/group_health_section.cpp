// uses-cert: stamp-file GOLD 92FF-4536-3D00-C95F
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
// uses-cert: stamp GOLD A7C5-8E1E-12AC-6D7C
bool sharesFit(std::span<const IHealthSection* const> parts)
{
    std::size_t total = kBraceBytes;
    for (const IHealthSection* part : parts) {
        total += quotaOf(part->name(), parts.size()) + 1;
    }
    return parts.empty() || total - 1 <= kMaxHealthSectionBytes;
}

/// Checks the number of parts, each part and then their shares.
// uses-cert: stamp GOLD 424B-08FA-21BD-7FAC
std::expected<void, HealthSectionError> checkParts(
    std::span<const IHealthSection* const> parts)
{
    if (parts.size() > kMaxHealthParts) {
        return std::unexpected(HealthSectionError::TooMany);
    }
    for (std::size_t index = 0; index < parts.size(); ++index) {
        const auto checked =
            checkHealthSection(parts.first(index), parts[index]);
        if (!checked.has_value()) {
            return checked;
        }
    }
    if (!sharesFit(parts)) {
        return std::unexpected(HealthSectionError::QuotaOverflow);
    }
    return {};
}

/// Writes the member of one part, keeping it within its share.
// uses-cert: stamp GOLD D453-CF89-40A6-B531
void addPart(JsonObjectBuilder& json, const IHealthSection& part,
             std::size_t partCount)
{
    const std::string_view name = part.name();
    const std::size_t label =
        quoteJsonText(name).size() + sizeof(kJsonNameSeparator) - 1;
    const std::size_t room = quotaOf(name, partCount) - label;
    json.addLiteral(name, healthValueOrNull(part, room));
}

}  // namespace

std::expected<GroupHealthSection, HealthSectionError>
// uses-cert: stamp GOLD E473-A1BF-95E9-27DF
GroupHealthSection::make(std::string_view name,
                         std::span<const IHealthSection* const> parts)
{
    if (name.empty()) {
        return std::unexpected(HealthSectionError::EmptyName);
    }
    const auto checked = checkParts(parts);
    if (!checked.has_value()) {
        return std::unexpected(checked.error());
    }
    GroupHealthSection group;
    group.name_ = name;
    std::ranges::copy(parts, group.parts_.begin());
    group.count_ = parts.size();
    return group;
}

// uses-cert: stamp GOLD 8FD1-6FD0-D8E0-662A
std::string_view GroupHealthSection::name() const { return name_; }

// uses-cert: stamp GOLD 3C01-D129-146F-3792
std::optional<std::string> GroupHealthSection::renderValue() const
{
    JsonObjectBuilder json;
    for (const IHealthSection* part : std::span(parts_).first(count_)) {
        addPart(json, *part, count_);
    }
    return json.str();
}

}  // namespace boot
