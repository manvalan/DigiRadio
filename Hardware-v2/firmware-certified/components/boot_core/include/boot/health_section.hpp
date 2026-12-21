// uses-cert: stamp-file GOLD D082-1142-495E-4AFF
/// @file
/// Port of one member a chapter adds to the health card.
#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace boot {

/// One member of the health card, written by the component that owns it.
/// Both calls run in the HTTP handler: they must not block and must not
/// access a bus, so they answer from cached values, safely against the task
/// that updates them.
// uses-cert: stamp GOLD 8C66-9091-48E7-2507
class IHealthSection {
public:
    /// Lets the concrete section release its resources.
    virtual ~IHealthSection() = default;

    /// Name of the member; always the same text, valid as long as the
    /// section.
    [[nodiscard]] virtual std::string_view name() const = 0;

    /// JSON value of the member (object, array, string or literal), or
    /// nullopt on failure. It must be valid JSON, proven by the tests of the
    /// section, and at most kMaxHealthSectionBytes long.
    [[nodiscard]] virtual std::optional<std::string> renderValue() const = 0;
};

}  // namespace boot
