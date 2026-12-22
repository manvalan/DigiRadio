// uses-cert: stamp-file GOLD CE9F-EB97-319A-6E08
/// @file
/// Checks of the value of a health section.

#include "boot/section_value.hpp"

#include <utility>

#include "boot/health_section_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 171E-4916-147E-F78F
SectionValue::SectionValue(std::string json) noexcept : json_(std::move(json))
{
}

// uses-cert: stamp GOLD 43CA-91E1-0157-43F0
std::expected<SectionValue, SectionValueError> SectionValue::make(
    std::string json)
{
    if (json.empty()) {
        return std::unexpected(SectionValueError::Empty);
    }
    if (json.size() > kMaxHealthSectionBytes) {
        return std::unexpected(SectionValueError::TooLarge);
    }
    return SectionValue{std::move(json)};
}

// uses-cert: stamp GOLD 3A28-BBA9-DFF4-3C5E
std::string_view SectionValue::text() const noexcept { return json_; }

// uses-cert: stamp GOLD 2814-09D7-6D92-F3D4
core::Size<core::bytes> SectionValue::size() const noexcept
{
    return core::Size<core::bytes>{
        static_cast<core::bytes::Rep>(json_.size())};
}

// uses-cert: stamp GOLD 62F2-1ED6-16E4-4256
std::optional<SectionValue> sectionValueOrNone(std::string json)
{
    auto value = SectionValue::make(std::move(json));
    if (!value.has_value()) {
        return std::nullopt;
    }
    return std::move(*value);
}

}  // namespace boot
