// uses-cert: stamp-file GOLD B5A9-0243-15AD-49C0
/// @file
/// The RDS reception as one section of the health card.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "radio/rds_source.hpp"

namespace radio_health {

/// The "rds" member: whether the chip hears RDS and the counters. It reads
/// what is published and asks nothing of the radio.
// uses-cert: stamp GOLD A7FB-4B27-94AD-B95C
class RdsHealthSection final : public boot::IHealthSection {
public:
    /// The source must outlive the section.
    explicit RdsHealthSection(const radio::IRdsSource& rds) noexcept;

    /// "rds".
    [[nodiscard]] boot::SectionName name() const override;

    /// The object, far below the limit of a section.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const radio::IRdsSource& rds_;
};

}  // namespace radio_health
