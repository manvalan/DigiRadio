// uses-cert: stamp-file GOLD EE96-B427-524D-56DD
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
// uses-cert: stamp GOLD 1157-458F-5A6A-6084
bool isTaken(std::span<const IHealthSection* const> sections,
             std::string_view name)
{
    return std::ranges::any_of(sections, [name](const auto* section) {
        return section->name() == name;
    });
}

/// Checks that the card can take this section after the earlier ones.
// uses-cert: stamp GOLD B4E8-523B-5153-0CF0
std::expected<void, HealthSectionError> checkCardSection(
    std::span<const IHealthSection* const> earlier,
    const IHealthSection* section)
{
    const auto checked = checkHealthSection(earlier, section);
    if (!checked.has_value()) {
        return checked;
    }
    if (std::ranges::find(kReservedHealthNames, section->name()) !=
        kReservedHealthNames.end()) {
        return std::unexpected(HealthSectionError::ReservedName);
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD FBB3-9B38-3616-F91D
std::expected<void, HealthSectionError> checkHealthSection(
    std::span<const IHealthSection* const> earlier,
    const IHealthSection* section)
{
    if (section == nullptr) {
        return std::unexpected(HealthSectionError::MissingSection);
    }
    if (section->name().empty()) {
        return std::unexpected(HealthSectionError::EmptyName);
    }
    if (section->name().size() > kMaxHealthSectionNameBytes) {
        return std::unexpected(HealthSectionError::NameTooLong);
    }
    if (isTaken(earlier, section->name())) {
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

// uses-cert: stamp GOLD 78B5-4C30-708C-DF36
std::expected<HealthSections, HealthSectionError> HealthSections::create(
    std::span<const IHealthSection* const> sections)
{
    if (sections.size() > kMaxHealthSections) {
        return std::unexpected(HealthSectionError::TooMany);
    }
    for (std::size_t index = 0; index < sections.size(); ++index) {
        const auto checked =
            checkCardSection(sections.first(index), sections[index]);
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
