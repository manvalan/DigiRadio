// uses-cert: stamp-file GOLD 2358-C9DF-AC7F-285B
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
// uses-cert: stamp GOLD 951F-8B8C-0C01-FB7E
class FakeSection final : public boot::IHealthSection {
public:
    /// Section with a name and a value; nullopt is a failed rendering.
    // uses-cert: stamp GOLD CCB8-5BAB-4E18-3DCA
    FakeSection(std::string name, std::optional<std::string> value)
        : name_(std::move(name)), value_(std::move(value))
    {
    }

    /// The chosen name, which must be one a section can take.
    // uses-cert: stamp GOLD 53FF-C857-8640-ABED
    [[nodiscard]] boot::SectionName name() const override
    {
        return boot::SectionName::check(name_).value();
    }

    /// The chosen value.
    // uses-cert: stamp GOLD AE8C-C0DF-0FD4-46C5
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
// uses-cert: stamp GOLD 32C6-3511-85BF-A37F
inline boot::BuildInfo sectionsBuild()
{
    return boot::BuildInfo{boot_test::kSectionsFirmware};
}

/// The error of a registration that must be refused.
// uses-cert: stamp GOLD A8A6-F827-D6FB-519B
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
