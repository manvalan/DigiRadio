// uses-cert: stamp-file GOLD 2028-1BE4-32C2-AE63
/// @file
/// The chip as one owner holds it: its tuners and its band.
#pragma once

#include "radio/band_switch.hpp"
#include "radio/health_box.hpp"
#include "radio/radio_parts.hpp"
#include "radio/radio_tuners.hpp"
#include "radio/self_tunes.hpp"
#include "radio/tuner_link.hpp"

namespace radio {

/// Tuners and band switch, shared by whoever carries out commands on the
/// radio task. About 4 KB with the tuners: keep it static.
// uses-cert: stamp GOLD B606-C298-2FDD-243A
struct RadioHardware {
    /// The collaborators and the box must outlive the hardware.
    RadioHardware(const RadioParts& parts, HealthBox& box) noexcept;

    /// The two tuners.
    RadioTuners tuners;
    /// The band the chip runs.
    BandSwitch band;
    /// The way to the FM commands that no tuner sends.
    TunerLink fmLink;
    /// The way to the DAB commands that no tuner sends.
    TunerLink dabLink;
    /// The tunes the radio made by itself.
    SelfTunes selfTunes{};
};

}  // namespace radio
