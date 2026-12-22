// uses-cert: stamp-file GOLD 6FAE-669F-E5CF-63D3
/// @file
/// The sections of the health card, checked once at composition.
#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <span>
#include <string>

#include "boot/health_section.hpp"
#include "boot/health_section_constants.hpp"

namespace boot {

/// Why a list of sections is refused.
enum class HealthSectionError {
    TooMany,
    MissingSection,
    EmptyName,
    NameTooLong,
    ReservedName,
    DuplicateName,
    QuotaOverflow
};

/// Immutable, bounded list of sections in the order they are written. It
/// does not own them: they must outlive it and every copy of it.
// uses-cert: stamp GOLD 23E5-5049-BF80-89AD
class HealthSections {
public:
    /// A list with no section.
    HealthSections() = default;

    /// The list of the given sections, or why they are refused. Pure.
    [[nodiscard]] static std::expected<HealthSections, HealthSectionError>
    create(std::span<const IHealthSection* const> sections);

    /// The sections, in the order of registration.
    [[nodiscard]] std::span<const IHealthSection* const> list() const;

private:
    std::array<const IHealthSection*, kMaxHealthSections> sections_{};
    std::size_t count_ = 0;
};

/// Checks that a section can join the ones accepted before it: it exists and
/// its name is neither empty, too long nor already taken. Pure.
[[nodiscard]] std::expected<void, HealthSectionError> checkHealthSection(
    std::span<const IHealthSection* const> earlier,
    const IHealthSection* section);

/// The value of a section, or null when it fails, is empty or is longer than
/// maxBytes.
[[nodiscard]] std::string healthValueOrNull(const IHealthSection& section,
                                            std::size_t maxBytes);

}  // namespace boot
