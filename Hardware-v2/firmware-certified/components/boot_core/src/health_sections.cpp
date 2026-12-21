// uses-cert: stamp-file GOLD 0A33-0366-990A-FF83
/// @file
/// Checks of the sections given to the health card.

#include "boot/health_sections.hpp"

#include <algorithm>
#include <string_view>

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

/// Checks that the card can take a member of this name.
// uses-cert: stamp GOLD F5D2-351D-CDD5-4F70
std::expected<void, HealthSectionError> checkName(std::string_view name)
{
    if (name.empty()) {
        return std::unexpected(HealthSectionError::EmptyName);
    }
    if (name.size() > kMaxHealthSectionNameBytes) {
        return std::unexpected(HealthSectionError::NameTooLong);
    }
    if (std::ranges::find(kReservedHealthNames, name) !=
        kReservedHealthNames.end()) {
        return std::unexpected(HealthSectionError::ReservedName);
    }
    return {};
}

/// Checks one section against the ones accepted before it.
// uses-cert: stamp GOLD 8637-6834-16E8-074E
std::expected<void, HealthSectionError> checkSection(
    std::span<const IHealthSection* const> earlier,
    const IHealthSection* section)
{
    if (section == nullptr) {
        return std::unexpected(HealthSectionError::MissingSection);
    }
    const auto named = checkName(section->name());
    if (!named.has_value()) {
        return named;
    }
    if (isTaken(earlier, section->name())) {
        return std::unexpected(HealthSectionError::DuplicateName);
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD 7954-19E7-D6E7-5DCF
std::expected<HealthSections, HealthSectionError> HealthSections::create(
    std::span<const IHealthSection* const> sections)
{
    if (sections.size() > kMaxHealthSections) {
        return std::unexpected(HealthSectionError::TooMany);
    }
    for (std::size_t index = 0; index < sections.size(); ++index) {
        const auto checked =
            checkSection(sections.first(index), sections[index]);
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
