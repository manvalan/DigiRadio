// uses-cert: stamp-file GOLD 3D13-D361-4F63-F050
/// @file
/// The chip as one owner holds it: its tuners and its band.
#pragma once

#include "radio/band_switch.hpp"
#include "radio/health_box.hpp"
#include "radio/radio_parts.hpp"
#include "radio/radio_tuners.hpp"

namespace radio {

/// Tuners and band switch, shared by whoever carries out commands on the
/// radio task. About 4 KB with the tuners: keep it static.
// uses-cert: stamp GOLD 4E4F-8B35-9551-E514
struct RadioHardware {
    /// The collaborators and the box must outlive the hardware.
    RadioHardware(const RadioParts& parts, HealthBox& box) noexcept;

    /// The two tuners.
    RadioTuners tuners;
    /// The band the chip runs.
    BandSwitch band;
};

}  // namespace radio
