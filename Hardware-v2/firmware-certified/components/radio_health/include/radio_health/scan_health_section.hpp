// uses-cert: stamp-file GOLD B6CD-602C-225A-797A
/// @file
/// The "scan" section of the health card: the last seek or scan.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "radio/scan_ports.hpp"

namespace radio_health {

/// The scan member of /api/health. It reads the published data only, so a
/// GET reaches neither the bus nor the radio task.
// uses-cert: stamp GOLD 1AFB-064B-1E16-AD69
class ScanHealthSection final : public boot::IHealthSection {
public:
    /// The source must outlive the section.
    explicit ScanHealthSection(const radio::IScanSource& source) noexcept;

    /// Always "scan".
    [[nodiscard]] boot::SectionName name() const override;

    /// State, kind, duration and completeness; it never fails.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const radio::IScanSource& source_;
};

}  // namespace radio_health
