// uses-cert: stamp-file GOLD FC8D-DE16-7162-4A4F
/// @file
/// A part of a health group whose section is built after the group.
#pragma once

#include <atomic>
#include <optional>

#include "boot/health_section.hpp"

namespace composition {

/// Stands in a health group for a section that the start builds later, as
/// the sleep timer and the clock of the services loop. Before bind() its
/// value is nullopt, which the group writes as null; after it, it is the
/// value of the section. The name is fixed when the part is built.
// uses-cert: stamp GOLD 2767-629F-47D7-7116
class LateHealthPart final : public boot::IHealthSection {
public:
    /// A part of the given name, bound to nothing.
    explicit LateHealthPart(boot::SectionName name) noexcept;

    /// Shows the section from now on; it must outlive the part.
    void bind(const boot::IHealthSection& section) noexcept;

    /// The name given when built.
    [[nodiscard]] boot::SectionName name() const override;

    /// The value of the bound section, nullopt before bind().
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    boot::SectionName name_;
    std::atomic<const boot::IHealthSection*> section_{nullptr};
};

}  // namespace composition
