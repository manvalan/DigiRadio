// uses-cert: stamp-file GOLD 81F3-0C92-78FB-C0EB
/// @file
/// The "scan" part of "radio_extra": the last seek or scan.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "radio/scan_ports.hpp"

namespace radio_health {

/// The scan part of the group "radio_extra" of /api/health. It reads the
/// published data only, so a GET reaches neither the bus nor the radio
/// task.
// uses-cert: stamp GOLD 2027-19DC-5E79-652F
class ScanHealthSection final : public boot::IHealthSection {
public:
    /// The source must outlive the section.
    explicit ScanHealthSection(const radio::IScanSource& source) noexcept;

    /// Always "scan".
    [[nodiscard]] boot::SectionName name() const override;

    /// State, kind, duration and completeness, and the last command the
    /// chip refused when there was one; it never fails.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const radio::IScanSource& source_;
};

}  // namespace radio_health
