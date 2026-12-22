// uses-cert: stamp-file GOLD 33D3-2150-7963-8D3B
/// @file
/// The RDS reception as one section of the health card.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "boot/health_section.hpp"
#include "radio/rds_source.hpp"

namespace radio_health {

/// The "rds" member: whether the chip hears RDS and the counters. It reads
/// what is published and asks nothing of the radio.
// uses-cert: stamp GOLD 782C-8F2A-9ECE-D933
class RdsHealthSection final : public boot::IHealthSection {
public:
    /// The source must outlive the section.
    explicit RdsHealthSection(const radio::IRdsSource& rds) noexcept;

    /// "rds".
    [[nodiscard]] std::string_view name() const override;

    /// The object, far below the limit of a section.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const radio::IRdsSource& rds_;
};

}  // namespace radio_health
