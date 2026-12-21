// uses-cert: stamp-file GOLD B544-2D4C-B10C-ECA0
/// @file
/// The sections of the health card, checked once at composition.
#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <span>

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
    DuplicateName
};

/// Immutable, bounded list of sections in the order they are written. It
/// does not own them: they must outlive it and every copy of it.
// uses-cert: stamp GOLD 2E86-A01A-0082-0E1A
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

}  // namespace boot
