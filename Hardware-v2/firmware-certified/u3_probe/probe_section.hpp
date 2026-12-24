// uses-cert: stamp-file GOLD 328F-3926-013F-FDAB
/// @file
/// The "u3_probe" health member.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "probe_record.hpp"

namespace u3probe {

/// Writes the record; it never touches a pin or a bus.
// uses-cert: stamp GOLD E1B6-0FFF-510E-AC73
class ProbeSection final : public boot::IHealthSection {
public:
    /// The record must outlive the section.
    // uses-cert: stamp GOLD 05A9-EAF0-5BEB-F036
    explicit ProbeSection(const ProbeRecord& record) noexcept
        : record_{record} {}

    /// "u3_probe".
    [[nodiscard]] boot::SectionName name() const override;

    /// {"state":"pending"}, or {"state":"done","probes":[...]}.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const ProbeRecord& record_;
};

}  // namespace u3probe
