// uses-cert: stamp-file GOLD BA69-F3CE-BE05-2807
/// @file
/// The members of the health route that the web side owns.
#pragma once

#include "ble_maint/record_health_section.hpp"
#include "boot/recovery_section.hpp"
#include "button/button_health.hpp"
#include "composition/chip_identity_source.hpp"
#include "composition/late_health_part.hpp"
#include "radio_health/radio_health_bridge.hpp"
#include "radio_health/radio_health_section.hpp"
#include "radio_extra_member.hpp"
#include "setup_ap/setup_ap_section.hpp"
#include "fs_wiring.hpp"
#include "services_wiring.hpp"

namespace firmware {

struct Foundations;

/// The radio health as the health route reads it: the "radio" object and
/// the group "radio_extra".
// uses-cert: stamp GOLD 7C91-2491-9288-CBCD
struct RadioHealthMember {
    /// The radio health, bound once the start builds the radio.
    radio_health::RadioHealthBridge bridge;
    /// "radio" section of the health route, over the bridge.
    radio_health::RadioHealthSection section{bridge};
    /// "radio_extra" section: store, crystal and slideshow, over the bridge.
    RadioExtraMember extra{bridge};
};

/// The sections of the health route bound while the board starts.
// uses-cert: stamp GOLD 04C6-29C6-6A16-893C
struct BoundSections {
    /// "services", bound once the start loaded the services.
    composition::LateHealthPart services{
        boot::SectionName::fixed("services")};
    /// "button", bound with the services loop.
    button::ButtonHealth button;
};

/// Members of the health route that the web side owns: the identity the
/// app reads, the recovery, password record, radio, filesystem, access
/// point, services and button sections.
// uses-cert: stamp GOLD BD4D-115C-9E49-CB25
struct HealthMembers {
    /// Reads the running image and binds the recovery and access point
    /// sections to what the start publishes.
    explicit HealthMembers(const Foundations& base);

    /// Identity the app reads in the card: image now, EEPROM identifier
    /// recorded by the start step that reads the EEPROM, chips from the
    /// checks of the diagnostics.
    composition::HealthIdentity identity;
    /// "recovery" section of the health route, which holds it.
    boot::RecoverySection recovery;
    /// Health member of the password record, written by the BLE service.
    ble_maint::RecordHealthSection record;
    /// The radio health and its section.
    RadioHealthMember radio;
    /// "fs" section of the health route, bound once the services exist.
    FsHealthCard fs;
    /// "setup_ap" section: state and fault of the access point.
    setup_ap::SetupApSection apSection;
    /// The sections bound once the start has built what they show.
    BoundSections bound;
};

}  // namespace firmware
