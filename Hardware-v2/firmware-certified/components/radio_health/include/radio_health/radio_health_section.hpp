// uses-cert: stamp-file GOLD AD04-D1CF-8D9F-1B1C
/// @file
/// The "radio" section of the health card.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "radio/radio_health_source.hpp"

namespace radio_health {

/// The radio member of /api/health. It renders the health the radio last
/// published, so a GET reaches neither the bus nor the radio task. The
/// composition root lists it among the boot::HealthSections.
// uses-cert: stamp GOLD 7257-333D-57E9-AE2A
class RadioHealthSection final : public boot::IHealthSection {
public:
    /// Reads the source it is given, which must outlive the section.
    explicit RadioHealthSection(
        const radio::IRadioHealthSource& radio) noexcept;

    /// Always "radio".
    [[nodiscard]] boot::SectionName name() const override;

    /// The radio object of this instant; it never fails.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const radio::IRadioHealthSource& radio_;
};

}  // namespace radio_health
