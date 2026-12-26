// uses-cert: stamp-file GOLD 3390-2A57-ED0D-FB3B
/// @file
/// The facts of the board, as the installer judges them.
#pragma once

#include "boot/boot_control.hpp"
#include "boot/boot_state_query.hpp"
#include "boot/wifi.hpp"
#include "platform/analog_gate.hpp"
#include "power/power_status_cell.hpp"
#include "recovery/installer_ports.hpp"
#include "recovery_shell/install_lock.hpp"

namespace recovery_shell {

/// Where the facts are read; all of it outlives the reader.
// uses-cert: stamp GOLD E355-0533-4193-F4DA
struct InstallFactSources {
    /// State of the running image.
    const boot::IBootStateQuery& image;
    /// The station.
    const boot::IWifi& wifi;
    /// Tells whether a restart has been asked for.
    const boot::IBootControl& control;
    /// The last round of the power monitor.
    const power::PowerStatusCell& power;
    /// The analog section.
    const platform::AnalogGate& gate;
    /// Tells whether another update holds the gate or the slot.
    const InstallLock& lock;
};

/// Reads the sources at each question. A fact that cannot be read is the
/// one that refuses.
// uses-cert: stamp GOLD 9594-8329-CCF8-E7F6
class BoardInstallFacts final : public recovery::IInstallFacts {
public:
    /// Reads through the sources.
    // uses-cert: stamp GOLD C3FC-1F3A-2314-549E
    explicit BoardInstallFacts(const InstallFactSources& sources) noexcept
        : sources_(sources)
    {
    }

    /// The board now. A confirmed image has closed its hour of listening:
    /// nothing else confirms it.
    [[nodiscard]] recovery::BoardFacts board() const override;

private:
    [[nodiscard]] recovery::PowerSupply supply() const;
    [[nodiscard]] recovery::OtaGate updates() const;
    [[nodiscard]] recovery::AnalogSection analog() const;
    [[nodiscard]] recovery::NetworkLink network() const;
    [[nodiscard]] recovery::SafeSwitch passage() const;

    InstallFactSources sources_;
};

}  // namespace recovery_shell
