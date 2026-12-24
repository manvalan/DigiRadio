// uses-cert: stamp-file GOLD A11B-B423-6686-65FB
/// @file
/// Checks of the sections given to the health card.

#include "boot/health_sections.hpp"

#include <algorithm>
#include <optional>
#include <string_view>

#include "boot/json_constants.hpp"

namespace boot {

namespace {

/// Whether one of the sections already has the name.
// uses-cert: stamp GOLD 7FE5-6F9F-B419-8EC4
bool isTaken(std::span<const IHealthSection* const> sections,
             std::string_view name)
{
    return std::ranges::any_of(sections, [name](const auto* section) {
        return section->name().text() == name;
    });
}

}  // namespace

// uses-cert: stamp GOLD EF79-DD18-8681-AD37
std::expected<void, HealthSectionError> checkHealthSection(
    std::span<const IHealthSection* const> earlier,
    const IHealthSection* section)
{
    if (section == nullptr) {
        return std::unexpected(HealthSectionError::MissingSection);
    }
    if (isTaken(earlier, section->name().text())) {
        return std::unexpected(HealthSectionError::DuplicateName);
    }
    return {};
}

// uses-cert: stamp GOLD F49B-D554-2769-7072
std::string healthValueOrNull(const IHealthSection& section,
                              std::size_t maxBytes)
{
    const std::optional<SectionValue> value = section.renderValue();
    if (!value.has_value() || value->text().size() > maxBytes) {
        return kJsonNull;
    }
    return std::string(value->text());
}

// uses-cert: stamp GOLD 5F2A-D770-8C5E-89EF
std::expected<HealthSections, HealthSectionError> HealthSections::create(
    std::span<const IHealthSection* const> sections)
{
    if (sections.size() > kMaxHealthSections) {
        return std::unexpected(HealthSectionError::TooMany);
    }
    for (std::size_t index = 0; index < sections.size(); ++index) {
        const auto checked =
            checkHealthSection(sections.first(index), sections[index]);
        if (!checked.has_value()) {
            return std::unexpected(checked.error());
        }
    }
    HealthSections accepted;
    std::ranges::copy(sections, accepted.sections_.begin());
    accepted.count_ = sections.size();
    return accepted;
}

// uses-cert: stamp GOLD 4A2D-F283-A1A5-16A6
std::span<const IHealthSection* const> HealthSections::list() const
{
    return std::span(sections_).first(count_);
}

}  // namespace boot
