// uses-cert: stamp-file GOLD FF5A-9506-658A-53D6
/// @file
/// One health section composed of the parts of several components.
#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "boot/health_group_constants.hpp"
#include "boot/health_section.hpp"
#include "boot/health_sections.hpp"

namespace boot {

/// A section whose value is an object with one member per part, named after
/// the part. A part that cannot be written, or is longer than its share, is
/// null and leaves the others as they are. It does not own the parts nor the
/// name: they must outlive it.
// uses-cert: stamp GOLD 371C-2308-DCB8-C82D
class GroupHealthSection final : public IHealthSection {
public:
    /// The group of the given parts, or why they are refused. A group of
    /// parts whose shares do not fit in one section is refused. Pure.
    [[nodiscard]] static std::expected<GroupHealthSection, HealthSectionError>
    make(std::string_view name,
         std::span<const IHealthSection* const> parts);

    /// The name of the group.
    [[nodiscard]] std::string_view name() const override;

    /// The object of the parts, at most kMaxHealthSectionBytes long.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    GroupHealthSection() = default;

    std::string_view name_;
    std::array<const IHealthSection*, kMaxHealthParts> parts_{};
    std::size_t count_ = 0;
};

}  // namespace boot
