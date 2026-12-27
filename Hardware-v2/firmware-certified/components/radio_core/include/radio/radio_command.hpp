// uses-cert: stamp-file GOLD 0DA5-80E2-C98D-FA07
/// @file
/// What the radio task can be asked to do.
#pragma once

#include <cstdint>
#include <variant>

#include "radio/antenna_capacitor.hpp"
#include "radio/band.hpp"
#include "radio/calibration_command.hpp"
#include "radio/dab_channel.hpp"
#include "radio/dab_command.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/scan_command.hpp"

namespace radio {

/// Who asks for a tune. A scan treats them differently: the tune of a
/// person takes the radio from it, the tune of the resume of the analog
/// side waits for its end. Every tune says it: there is no default.
enum class TuneOrigin : std::uint8_t {
    /// A person: a tune, play or preset of the app.
    Person,
    /// The resume of the saved station at a power-on of the analog side.
    Resume,
};

namespace command {

/// Boot the application of a band, unless it already runs.
// uses-cert: stamp GOLD 55AD-FAFF-90ED-D86E
struct Boot {
    /// The band wanted.
    Band band;
};

/// Tune an FM channel, booting FM when needed.
// uses-cert: stamp GOLD 0ECB-ED7B-1AD2-4066
struct TuneFm {
    /// The channel.
    FmFrequency frequency;
    /// Who asks.
    TuneOrigin origin;
    /// The antenna capacitor.
    AntennaCapacitor capacitor = AntennaCapacitor::automatic();
};

/// Tune a DAB channel, booting DAB and giving it the plan when needed.
// uses-cert: stamp GOLD 15FC-F516-0501-E7CE
struct TuneDab {
    /// The channel.
    DabChannel channel;
    /// Who asks.
    TuneOrigin origin;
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
                                   command::CancelScan, command::AdvanceScan>;

}  // namespace radio
