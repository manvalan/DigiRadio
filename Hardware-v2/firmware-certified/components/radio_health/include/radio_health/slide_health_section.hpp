// uses-cert: stamp-file GOLD 6CF5-C765-3D57-1989
/// @file
/// The slideshow of the DAB radio as a part of the health group.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "radio/slide_health.hpp"

namespace radio_health {

/// The "slides" part of the group "radio_extra": where the pictures are
/// kept, how many were shown and how many data were dropped. It renders
/// what the radio task last published, so a GET never reads the counters
/// of the collector.
// uses-cert: stamp GOLD 0DB5-2252-C32E-C919
class SlideHealthSection final : public boot::IHealthSection {
public:
    /// The source must outlive the section.
    explicit SlideHealthSection(
        const radio::ISlideHealthSource& slides) noexcept;

    /// Always "slides".
    [[nodiscard]] boot::SectionName name() const override;

    /// The object of this instant, within its share of the group; it never
    /// fails.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const radio::ISlideHealthSource& slides_;
};

}  // namespace radio_health
