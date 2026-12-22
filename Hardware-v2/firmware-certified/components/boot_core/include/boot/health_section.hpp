// uses-cert: stamp-file GOLD 546E-2104-DF1F-06FC
/// @file
/// Port of one member a chapter adds to the health card.
#pragma once

#include <optional>

#include "boot/section_name.hpp"
#include "boot/section_value.hpp"

namespace boot {

/// One member of the health card, written by the component that owns it.
/// Both calls run in the HTTP handler: they must not block and must not
/// access a bus, so they answer from cached values, safely against the task
/// that updates them.
// uses-cert: stamp GOLD D2CF-FE57-3E80-75DD
class IHealthSection {
public:
    /// Lets the concrete section release its resources.
    virtual ~IHealthSection() = default;

    /// Name of the member; always the same text, valid as long as the
    /// section.
    [[nodiscard]] virtual SectionName name() const = 0;

    /// JSON value of the member (object, array, string or literal), or
    /// nullopt on failure. A text that is not one is no SectionValue and the
    /// member is written as null.
    [[nodiscard]] virtual std::optional<SectionValue> renderValue() const = 0;
};

}  // namespace boot
