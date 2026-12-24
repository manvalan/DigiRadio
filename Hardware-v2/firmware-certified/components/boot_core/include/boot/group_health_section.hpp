// uses-cert: stamp-file GOLD 7C37-B18B-9E0D-67B7
/// @file
/// One health section composed of the parts of several components.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "boot/health_group_constants.hpp"
#include "boot/health_section.hpp"
#include "boot/health_sections.hpp"

namespace boot {

/// Why the parts of a group are refused.
enum class GroupHealthError : std::uint8_t {
    TooMany,
    MissingSection,
    DuplicateName,
    QuotaOverflow
};

/// A section whose value is an object with one member per part, named after
/// the part. A part that cannot be written, or is longer than its share, is
/// null and leaves the others as they are. It does not own the parts nor the
/// name: they must outlive it.
// uses-cert: stamp GOLD 6361-5E41-5AA8-16F3
class GroupHealthSection final : public IHealthSection {
public:
    /// The group of the given parts, or why they are refused. A group of
    /// parts whose shares do not fit in one section is refused. Pure.
    [[nodiscard]] static std::expected<GroupHealthSection, GroupHealthError>
    make(SectionName name,
         std::span<const IHealthSection* const> parts);

    /// The name of the group.
    [[nodiscard]] SectionName name() const override;

    /// The object of the parts, at most kMaxHealthSectionBytes long.
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    /// An empty group of this name.
    explicit GroupHealthSection(SectionName name) noexcept;

    SectionName name_;
    std::array<const IHealthSection*, kMaxHealthParts> parts_{};
    std::size_t count_ = 0;
};

}  // namespace boot
