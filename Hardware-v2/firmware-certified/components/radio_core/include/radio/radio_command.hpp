// uses-cert: stamp-file GOLD EBD6-773C-A4ED-C181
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
#include "radio/scan_command.hpp"

namespace radio {

namespace command {

/// Boot the application of a band, unless it already runs.
// uses-cert: stamp GOLD 0A59-A098-7DEB-797A
struct Boot {
    /// The band wanted.
    Band band;
};

/// Tune an FM channel, booting FM when needed.
// uses-cert: stamp GOLD A19B-BC19-7BA7-F917
struct TuneFm {
    /// The channel.
    FmFrequency frequency;
    /// The antenna capacitor.
    AntennaCapacitor capacitor = AntennaCapacitor::automatic();
};

/// Tune a DAB channel, booting DAB and giving it the plan when needed.
// uses-cert: stamp GOLD 5239-AD24-7C46-42A8
struct TuneDab {
    /// The channel.
    DabChannel channel;
    /// The antenna capacitor.
    AntennaCapacitor capacitor = AntennaCapacitor::automatic();
};

/// Read the services of the tuned DAB ensemble.
// uses-cert: stamp GOLD C781-75F7-A092-A6F3
struct LoadServices {};

/// Play a service of the loaded list.
// uses-cert: stamp GOLD 5311-0370-8576-1F8F
struct StartService {
    /// The service and its component.
    DabServiceRef service;
};

/// Stop the service that plays, if any.
// uses-cert: stamp GOLD 9A99-4CB5-E197-AD77
struct StopService {};

/// Read the signal of the running band again, for the health, and on DAB
/// the service list when the chip has a new one. Ok, with nothing to do,
/// when no application runs.
// uses-cert: stamp GOLD A88D-90FD-E498-852C
struct Refresh {};

/// Hold the chip in reset. Works with the analog side off too.
// uses-cert: stamp GOLD BE49-1C2F-5337-200D
struct Shutdown {};

}  // namespace command

/// One command of the radio task.
using RadioCommand = std::variant<command::Boot, command::TuneFm,
                                   command::TuneDab, command::LoadServices,
                                   command::StartService,
                                   command::StopService, command::Refresh,
                                   command::Shutdown,
                                   command::Calibration, command::StartScan,
                                   command::CancelScan, command::AdvanceScan>;

}  // namespace radio
