// uses-cert: stamp-file GOLD 4B7E-37A9-3684-5F7D
/// @file
/// The "scan" section of the health card: the last seek or scan.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "boot/health_section.hpp"
#include "radio/scan_ports.hpp"

namespace radio_health {

/// The scan member of /api/health. It reads the published data only, so a
/// GET reaches neither the bus nor the radio task.
// uses-cert: stamp GOLD 1C71-6366-36C3-1005
class ScanHealthSection final : public boot::IHealthSection {
public:
    /// The source must outlive the section.
    explicit ScanHealthSection(const radio::IScanSource& source) noexcept;

    /// Always "scan".
    [[nodiscard]] std::string_view name() const override;

    /// State, kind, duration and completeness; it never fails.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const radio::IScanSource& source_;
};

}  // namespace radio_health
