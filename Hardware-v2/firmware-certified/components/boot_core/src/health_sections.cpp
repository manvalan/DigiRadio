// uses-cert: stamp-file GOLD 2D1A-BD83-4CEB-1EE9
/// @file
/// Checks of the sections given to the health card.

#include "boot/health_sections.hpp"

#include <algorithm>
#include <optional>
#include <string_view>
#include <utility>

#include "boot/json_constants.hpp"

namespace boot {

namespace {

/// Whether one of the sections already has the name.
// uses-cert: stamp GOLD 7316-157C-4C57-AC4D
bool isTaken(std::span<const IHealthSection* const> sections,
             std::string_view name)
{
    return std::ranges::any_of(sections, [name](const auto* section) {
        return section->name().text() == name;
    });
}

}  // namespace

// uses-cert: stamp GOLD 3881-7411-4904-691B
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

// uses-cert: stamp GOLD DE57-0523-97F3-5BEE
std::string healthValueOrNull(const IHealthSection& section,
                              std::size_t maxBytes)
{
    std::optional<std::string> value = section.renderValue();
    if (!value.has_value() || value->empty() || value->size() > maxBytes) {
        return kJsonNull;
    }
    return std::move(*value);
}

// uses-cert: stamp GOLD 3C3C-0907-F181-BB34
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

// uses-cert: stamp GOLD D1B8-F8CF-DAEE-2A08
std::span<const IHealthSection* const> HealthSections::list() const
{
    return std::span(sections_).first(count_);
}

}  // namespace boot
