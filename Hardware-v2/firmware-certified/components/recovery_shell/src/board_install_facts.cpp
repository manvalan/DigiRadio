// uses-cert: stamp-file GOLD 8248-3E92-07C4-EA08
/// @file
/// From the sources of the board to the facts of the installer.

#include "recovery_shell/board_install_facts.hpp"

#include <optional>

namespace recovery_shell {

// uses-cert: stamp GOLD C522-815C-313B-0A30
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
// uses-cert: stamp GOLD 4974-11D8-A05A-10BF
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

// uses-cert: stamp GOLD 6DCD-04B2-64FD-A74F
recovery::OtaGate BoardInstallFacts::updates() const
{
    return sources_.lock.takenByOthers() ? recovery::OtaGate::Busy
                                         : recovery::OtaGate::Idle;
}

// uses-cert: stamp GOLD A431-6756-0410-B129
recovery::AnalogSection BoardInstallFacts::analog() const
{
    return sources_.gate.analogEnabled() ? recovery::AnalogSection::On
                                         : recovery::AnalogSection::Off;
}

// uses-cert: stamp GOLD BA4C-0115-6531-B9A7
recovery::NetworkLink BoardInstallFacts::network() const
{
    return sources_.wifi.isConnected() ? recovery::NetworkLink::Up
                                       : recovery::NetworkLink::Down;
}

// uses-cert: stamp GOLD 200E-E6D5-0647-8DE4
recovery::SafeSwitch BoardInstallFacts::passage() const
{
    return sources_.control.restartState() == boot::RestartState::Idle
               ? recovery::SafeSwitch::None
               : recovery::SafeSwitch::InProgress;
}

}  // namespace recovery_shell
