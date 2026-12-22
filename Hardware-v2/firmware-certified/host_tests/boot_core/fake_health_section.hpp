// uses-cert: stamp-file GOLD 5C74-92FC-EFD1-C6FA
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
// uses-cert: stamp GOLD C52F-5CC5-4A44-43EF
class FakeSection final : public boot::IHealthSection {
public:
    /// Section with a name and a value; nullopt is a failed rendering.
    // uses-cert: stamp GOLD 2373-3102-9F6B-974D
    FakeSection(std::string name, std::optional<std::string> value)
        : name_(std::move(name)), value_(std::move(value))
    {
    }

    /// The chosen name.
    // uses-cert: stamp GOLD AB92-8241-0D53-B005
    [[nodiscard]] std::string_view name() const override { return name_; }

    /// The chosen value.
    // uses-cert: stamp GOLD A412-B498-856B-55E8
    [[nodiscard]] std::optional<std::string> renderValue() const override
    {
        return value_;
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
