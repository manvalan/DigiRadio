// uses-cert: stamp-file GOLD 5226-D968-F51E-0925
/// @file
/// The slideshow of the DAB radio as one section of the health card.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "radio/slide_health.hpp"

namespace radio_health {

/// The "radio_slides" member: where the pictures are kept, how many were
/// shown and how many data were dropped. It renders what the radio task
/// last published, so a GET never reads the counters of the collector.
/// The composition root lists it among the boot::HealthSections.
// uses-cert: stamp GOLD 3ABF-9094-0290-F131
class SlideHealthSection final : public boot::IHealthSection {
public:
    /// The source must outlive the section.
    explicit SlideHealthSection(
        const radio::ISlideHealthSource& slides) noexcept;

    /// Always "radio_slides".
    [[nodiscard]] boot::SectionName name() const override;

    /// The object of this instant, far below the limit of a section; it
    /// never fails.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const radio::ISlideHealthSource& slides_;
};

}  // namespace radio_health
