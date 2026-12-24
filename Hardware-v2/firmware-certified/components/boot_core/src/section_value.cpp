// uses-cert: stamp-file GOLD 2834-4F4F-1C66-4484
/// @file
/// Checks of the value of a health section.

#include "boot/section_value.hpp"

#include <utility>

#include "boot/health_section_constants.hpp"
#include "core/json.hpp"

namespace boot {

namespace {

/// What a section value may be: one JSON value within these bounds.
constexpr core::json::Limits kValueLimits{
    core::Size<core::bytes>{kMaxHealthSectionBytes},
    core::json::NestingDepth::fixed(kMaxSectionValueDepth),
    core::json::MemberCount::fixed(kMaxSectionValueMembers)};

}  // namespace

// uses-cert: stamp GOLD 117F-4285-9EE8-3683
SectionValue::SectionValue(std::string json) noexcept : json_(std::move(json))
{
}

// uses-cert: stamp GOLD 68B3-827B-8873-505D
std::expected<SectionValue, SectionValueError> SectionValue::make(
    std::string json)
{
    if (json.empty()) {
        return std::unexpected(SectionValueError::Empty);
    }
    if (json.size() > kMaxHealthSectionBytes) {
        return std::unexpected(SectionValueError::TooLarge);
    }
    if (!core::json::recognize(json, kValueLimits).has_value()) {
        return std::unexpected(SectionValueError::NotJson);
    }
    return SectionValue{std::move(json)};
}

// uses-cert: stamp GOLD 3C8D-E2E8-6FD4-1AB3
std::string_view SectionValue::text() const noexcept { return json_; }

// uses-cert: stamp GOLD 7197-1F03-AA24-7B40
core::Size<core::bytes> SectionValue::size() const noexcept
{
    return core::Size<core::bytes>{
        static_cast<core::bytes::Rep>(json_.size())};
}

// uses-cert: stamp GOLD 9F6D-CD39-4990-4947
std::optional<SectionValue> sectionValueOrNone(std::string json)
{
    auto value = SectionValue::make(std::move(json));
    if (!value.has_value()) {
        return std::nullopt;
    }
    return std::move(*value);
}

}  // namespace boot
