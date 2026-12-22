// uses-cert: stamp-file GOLD EA9B-311A-6712-0FDE
/// @file
/// The section the health card tests register, and their common helpers.
#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "boot/health_render.hpp"
#include "boot/health_section.hpp"
#include "boot/health_sections.hpp"
#include "health_sections_test_constants.hpp"

namespace boot_test {

/// A section that answers the name and the value the test chose.
// uses-cert: stamp GOLD D73A-ACD0-A32D-BCDA
class FakeSection final : public boot::IHealthSection {
public:
    /// Section with a name and a value; nullopt is a failed rendering.
    // uses-cert: stamp GOLD 2373-3102-9F6B-974D
    FakeSection(std::string name, std::optional<std::string> value)
        : name_(std::move(name)), value_(std::move(value))
    {
    }

    /// The chosen name, which must be one a section can take.
    // uses-cert: stamp GOLD D0F7-4DF3-0D6C-C105
    [[nodiscard]] boot::SectionName name() const override
    {
        return boot::SectionName::check(name_).value();
    }

    /// The chosen value.
    // uses-cert: stamp GOLD 9DC9-E17D-C803-C51F
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override
    {
        return value_.and_then(boot::sectionValueOrNone);
    }

private:
    std::string name_;
    std::optional<std::string> value_;
};

/// The sample build.
// uses-cert: stamp GOLD C8D3-2D08-9068-0CEC
inline boot::BuildInfo sectionsBuild()
{
    return boot::BuildInfo{boot_test::kSectionsFirmware};
}

/// The error of a registration that must be refused.
// uses-cert: stamp GOLD 7004-C54F-7690-3385
inline std::optional<boot::HealthSectionError> refusal(
    std::span<const boot::IHealthSection* const> list)
{
    const auto sections = boot::HealthSections::create(list);
    if (sections.has_value()) {
        return std::nullopt;
    }
    return sections.error();
}

}  // namespace boot_test
