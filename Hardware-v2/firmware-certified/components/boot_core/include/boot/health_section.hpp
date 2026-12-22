// uses-cert: stamp-file GOLD CE6C-6E1D-E44E-299D
/// @file
/// Port of one member a chapter adds to the health card.
#pragma once

#include <optional>
#include <string>

#include "boot/section_name.hpp"

namespace boot {

/// One member of the health card, written by the component that owns it.
/// Both calls run in the HTTP handler: they must not block and must not
/// access a bus, so they answer from cached values, safely against the task
/// that updates them.
// uses-cert: stamp GOLD 212C-712C-FC68-6BD1
class IHealthSection {
public:
    /// Lets the concrete section release its resources.
    virtual ~IHealthSection() = default;

    /// Name of the member; always the same text, valid as long as the
    /// section.
    [[nodiscard]] virtual SectionName name() const = 0;

    /// JSON value of the member (object, array, string or literal), or
    /// nullopt on failure. It must be valid JSON, proven by the tests of the
    /// section, and at most kMaxHealthSectionBytes long.
    [[nodiscard]] virtual std::optional<std::string> renderValue() const = 0;
};

}  // namespace boot
