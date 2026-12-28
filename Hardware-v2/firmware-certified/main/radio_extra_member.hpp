// uses-cert: stamp-file GOLD 6A46-800E-DA85-4C8E
/// @file
/// The health group "radio_extra": what the radio object has no room for.
#pragma once

#include <expected>
#include <optional>

#include "boot/group_health_section.hpp"
#include "composition/late_health_part.hpp"
#include "radio/radio_health_source.hpp"
#include "radio/scan_ports.hpp"
#include "radio_health/radio_extra_parts.hpp"
#include "radio_health/scan_health_section.hpp"

namespace firmware {

/// The section "radio_extra": the part "store", over the health the radio
/// publishes, and "scan", null until the start builds the radio. The radio
/// object keeps the crystal: with it too this group would not fit one
/// section at its longest (health_group_constants.hpp).
// uses-cert: stamp GOLD D18C-A372-BF9E-1A5D
struct RadioExtraMember {
    /// Builds the parts over the radio health, which must outlive them, and
    /// the group over the parts.
    explicit RadioExtraMember(const radio::IRadioHealthSource& radio);

    /// Shows the last seek or scan from now on. Called once, by the start
    /// that builds the radio; the source must outlive the member.
    void bindScan(const radio::IScanSource& source);

    /// "store": the image store and the copy in use.
    radio_health::StoreHealthSection store;
    /// "scan": the last seek or scan, bound once the radio exists.
    composition::LateHealthPart scan;
    /// The section the scan part shows, built by bindScan().
    std::optional<radio_health::ScanHealthSection> scanSection;
    /// The parts as one group, or why they were refused.
    std::expected<boot::GroupHealthSection, boot::GroupHealthError> group;
    /// The member of the card: the group, null if it was refused, which the
    /// tests of the composition rule out.
    composition::LateHealthPart section;
};

}  // namespace firmware
