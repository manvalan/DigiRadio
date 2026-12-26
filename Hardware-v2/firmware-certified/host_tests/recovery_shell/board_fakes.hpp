// uses-cert: stamp-file GOLD E3F7-D000-338A-5406
/// @file
/// The board as BoardInstallFacts reads it.
#pragma once

#include <expected>
#include <string>

#include "boot/boot_control.hpp"
#include "boot/boot_state_query.hpp"
#include "boot/wifi.hpp"
#include "gate_rig.hpp"
#include "power/power_status_cell.hpp"
#include "recovery_shell/board_install_facts.hpp"

namespace recovery_shell_test {

/// The state of the running image.
// uses-cert: stamp GOLD 201C-75E4-5316-D3F8
class FakeImageState final : public boot::IBootStateQuery {
public:
    boot::BootImageState state = boot::BootImageState::Valid;

    // uses-cert: stamp GOLD B150-B7D2-AC98-9F61
    boot::BootImageState runningState() const noexcept override
    {
        return state;
    }
};

/// The station.
// uses-cert: stamp GOLD 7FBA-347B-D899-2C89
class FakeWifi final : public boot::IWifi {
public:
    bool connected = true;

    // uses-cert: stamp GOLD DE62-5607-B9A5-640D
    std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials&) override
    {
        return {};
    }
    // uses-cert: stamp GOLD F3C5-F177-FA4A-7B1E
    bool isConnected() const override { return connected; }
    // uses-cert: stamp GOLD 393B-831C-2C5E-EB7B
    std::string ipAddress() const override { return {}; }
};

/// The boot control, of which only the restart state is read.
// uses-cert: stamp GOLD D06F-61BA-497A-77C2
class FakeControl final : public boot::IBootControl {
public:
    boot::RestartState restarting = boot::RestartState::Idle;

    // uses-cert: stamp GOLD 76E6-4EAC-8AE4-759C
    std::expected<void, boot::BootError> selectSlot(
        boot::SlotNumber) override
    {
        return {};
    }
    // uses-cert: stamp GOLD 14FB-A166-39E4-8000
    std::expected<void, boot::BootError> confirmRunning() override
    {
        return {};
    }
    // uses-cert: stamp GOLD 227A-C5CC-E9F6-518B
    std::expected<void, boot::BootError> rejectRunning() override
    {
        return {};
    }
    // uses-cert: stamp GOLD E84A-4358-92F9-2C44
    void restart() override {}
    // uses-cert: stamp GOLD 863B-6A48-B2A5-2263
    boot::RestartState restartState() const noexcept override
    {
        return restarting;
    }
};

/// What is only read: the image, the station, the restart and the supply.
// uses-cert: stamp GOLD 257A-E7D1-21F4-FD82
struct FakeReadings {
    FakeImageState image;
    FakeWifi wifi;
    FakeControl control;
    power::PowerStatusCell power;
};

/// A board that lets an installation start: confirmed, online, analog off,
/// with something at the input.
// uses-cert: stamp GOLD 5097-DE82-9D35-411B
struct FakeBoard {
    FakeReadings read;
    platform_test::FakePowerDomain domain;
    recovery_shell::SlotClaim claim;
    recovery_shell::InstallLock lock{domain.gate, claim};
    recovery_shell::BoardInstallFacts facts{
        {read.image, read.wifi, read.control, read.power, domain.gate,
         lock}};

    // uses-cert: stamp GOLD C472-AC0C-61F9-318A
    FakeBoard() { feed(power::VbusPresence::Present); }

    /// A round of the power monitor with this at the input.
    // uses-cert: stamp GOLD 455A-BE2D-EC48-599A
    void feed(power::VbusPresence input)
    {
        power::PowerStatus status;
        status.reading = power::ChargerReading{.status = {}, .vbus = input};
        read.power.onRound(status, {});
    }
};

}  // namespace recovery_shell_test
