// uses-cert: stamp-file GOLD 8DE2-3122-0070-BD1B
/// @file
/// What the radio task can be asked to do.
#pragma once

#include <variant>

#include "radio/antenna_capacitor.hpp"
#include "radio/band.hpp"
#include "radio/calibration_command.hpp"
#include "radio/dab_channel.hpp"
#include "radio/dab_command.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/property_command.hpp"
#include "radio/scan_command.hpp"

namespace radio {

namespace command {

/// Boot the application of a band, unless it already runs.
// uses-cert: stamp GOLD 55AD-FAFF-90ED-D86E
struct Boot {
    /// The band wanted.
    Band band;
};

/// Tune an FM channel, booting FM when needed.
// uses-cert: stamp GOLD 64AA-03CC-1B54-7A4C
struct TuneFm {
    /// The channel.
    FmFrequency frequency;
    /// The antenna capacitor.
    AntennaCapacitor capacitor = AntennaCapacitor::automatic();
};

/// Tune a DAB channel, booting DAB and giving it the plan when needed.
// uses-cert: stamp GOLD 42C3-937C-4179-9DC3
struct TuneDab {
    /// The channel.
    DabChannel channel;
    /// The antenna capacitor.
    AntennaCapacitor capacitor = AntennaCapacitor::automatic();
};

/// Read the services of the tuned DAB ensemble.
// uses-cert: stamp GOLD 4ADA-FB39-8BF3-1DD1
struct LoadServices {};

/// Play a service of the loaded list.
// uses-cert: stamp GOLD EDEB-C061-006D-B78E
struct StartService {
    /// The service and its component.
    DabServiceRef service;
};

/// Stop the service that plays, if any.
// uses-cert: stamp GOLD 8D4A-940E-A652-F1D9
struct StopService {};

/// Read the signal of the running band again, for the health, and on DAB
/// the service list when the chip has a new one. Ok, with nothing to do,
/// when no application runs.
// uses-cert: stamp GOLD 7F2A-BB23-7800-4374
struct Refresh {};

/// Hold the chip in reset. Works with the analog side off too.
// uses-cert: stamp GOLD E24D-4F18-EAEA-5B39
struct Shutdown {};

}  // namespace command

/// One command of the radio task.
using RadioCommand = std::variant<command::Boot, command::TuneFm,
                                   command::TuneDab, command::LoadServices,
                                   command::StartService,
                                   command::StopService, command::Refresh,
                                   command::Shutdown,
                                   command::Calibration, command::StartScan,
                                   command::CancelScan, command::AdvanceScan,
                                   command::ChipProperty>;

}  // namespace radio
