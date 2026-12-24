// uses-cert: stamp-file GOLD 69DB-26D6-C733-A92C
/// @file
/// From the sources of the board to the facts of the installer.

#include "recovery_shell/board_install_facts.hpp"

#include <optional>

namespace recovery_shell {

// uses-cert: stamp GOLD 6FCC-7530-3CBF-3198
recovery::BoardFacts BoardInstallFacts::board() const
{
    const bool confirmed =
        sources_.image.runningState() == boot::BootImageState::Valid;
    return {confirmed ? recovery::ImageTrust::Confirmed
                      : recovery::ImageTrust::OnTrial,
            confirmed ? recovery::ListeningHour::Closed
                      : recovery::ListeningHour::Open,
            updates(),
            analog(),
            supply(),
            network(),
            passage()};
}

/// Enough with something at the input, or with a battery read as normal.
// uses-cert: stamp GOLD A9EE-580E-BBCB-E72B
recovery::PowerSupply BoardInstallFacts::supply() const
{
    const auto report = sources_.power.report();
    if (!report) {
        return recovery::PowerSupply::LowWithoutInput;
    }
    const auto& reading = report->status.reading;
    const bool fed =
        (reading && reading->vbus == power::VbusPresence::Present) ||
        report->battery == power::BatteryState::Normal;
    return fed ? recovery::PowerSupply::Sufficient
               : recovery::PowerSupply::LowWithoutInput;
}

// uses-cert: stamp GOLD 1679-CD2D-A149-0AA5
recovery::OtaGate BoardInstallFacts::updates() const
{
    return sources_.lock.takenByOthers() ? recovery::OtaGate::Busy
                                         : recovery::OtaGate::Idle;
}

// uses-cert: stamp GOLD 0A30-CC45-3CB5-8C71
recovery::AnalogSection BoardInstallFacts::analog() const
{
    return sources_.gate.analogEnabled() ? recovery::AnalogSection::On
                                         : recovery::AnalogSection::Off;
}

// uses-cert: stamp GOLD 907B-C8F6-05B4-FCB1
recovery::NetworkLink BoardInstallFacts::network() const
{
    return sources_.wifi.isConnected() ? recovery::NetworkLink::Up
                                       : recovery::NetworkLink::Down;
}

// uses-cert: stamp GOLD 04D9-04CE-F73C-8B94
recovery::SafeSwitch BoardInstallFacts::passage() const
{
    return sources_.control.restartState() == boot::RestartState::Idle
               ? recovery::SafeSwitch::None
               : recovery::SafeSwitch::InProgress;
}

}  // namespace recovery_shell
