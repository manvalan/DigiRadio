// uses-cert: stamp-file GOLD D088-F110-630B-0E8F
/// @file
/// The health group "radio_extra": what the radio object has no room for.
#pragma once

#include <expected>
#include <optional>

#include "boot/group_health_section.hpp"
#include "composition/late_health_part.hpp"
#include "radio/radio_health_source.hpp"
#include "radio/slide_health.hpp"
#include "radio_health/radio_extra_parts.hpp"
#include "radio_health/slide_health_section.hpp"

namespace firmware {

/// The section "radio_extra": the parts "store" and "xtal", over the health
/// the radio publishes, and "slides", null until the start builds the
/// radio. The radio object at its longest fills its own section; "rds" and
/// "scan" have no room here (health_group_constants.hpp).
// uses-cert: stamp GOLD B65E-8A06-EE54-99ED
struct RadioExtraMember {
    /// Builds the parts over the radio health, which must outlive them, and
    /// the group over the parts.
    explicit RadioExtraMember(const radio::IRadioHealthSource& radio);

    /// Shows the slideshow from now on. Called once, by the start that
    /// builds the radio; the source must outlive the member.
    void bindSlides(const radio::ISlideHealthSource& source);

    /// "store": the image store and the copy in use.
    radio_health::StoreHealthSection store;
    /// "xtal": the crystal values and their records.
    radio_health::XtalHealthSection xtal;
    /// "slides": the slideshow, bound once the radio exists.
    composition::LateHealthPart slides;
    /// The section the slides part shows, built by bindSlides().
    std::optional<radio_health::SlideHealthSection> slideSection;
    /// The parts as one group, or why they were refused.
    std::expected<boot::GroupHealthSection, boot::GroupHealthError> group;
    /// The member of the card: the group, null if it was refused, which the
    /// tests of the composition rule out.
    composition::LateHealthPart section;
};

}  // namespace firmware
