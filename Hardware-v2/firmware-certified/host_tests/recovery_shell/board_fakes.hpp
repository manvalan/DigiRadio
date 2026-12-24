// uses-cert: stamp-file GOLD CD00-AC08-C1FC-DF69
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
// uses-cert: stamp GOLD DDBC-50E1-24D3-28DF
class FakeImageState final : public boot::IBootStateQuery {
public:
    boot::BootImageState state = boot::BootImageState::Valid;

    // uses-cert: stamp GOLD E1AD-99D5-1457-4A45
    boot::BootImageState runningState() const noexcept override
    {
        return state;
    }
};

/// The station.
// uses-cert: stamp GOLD 54A4-B4A3-215F-C182
class FakeWifi final : public boot::IWifi {
public:
    bool connected = true;

    // uses-cert: stamp GOLD 576F-116F-44C9-C9C3
    std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials&) override
    {
        return {};
    }
    // uses-cert: stamp GOLD 51E9-7B8B-4C08-7BA6
    bool isConnected() const override { return connected; }
    // uses-cert: stamp GOLD 50F6-92A0-3B5F-B927
    std::string ipAddress() const override { return {}; }
};

/// The boot control, of which only the restart state is read.
// uses-cert: stamp GOLD FB12-271B-6E55-FC4B
class FakeControl final : public boot::IBootControl {
public:
    boot::RestartState restarting = boot::RestartState::Idle;

    // uses-cert: stamp GOLD 3D96-8782-A437-5DAA
    std::expected<void, boot::BootError> selectSlot(
        boot::SlotNumber) override
    {
        return {};
    }
    // uses-cert: stamp GOLD 9867-520C-2023-2EB4
    std::expected<void, boot::BootError> confirmRunning() override
    {
        return {};
    }
    // uses-cert: stamp GOLD 1055-7440-47AF-E0F5
    std::expected<void, boot::BootError> rejectRunning() override
    {
        return {};
    }
    // uses-cert: stamp GOLD C9A0-FEEB-EA80-3FAD
    void restart() override {}
    // uses-cert: stamp GOLD 7DC4-B904-3CB4-C240
    boot::RestartState restartState() const noexcept override
    {
        return restarting;
    }
};

/// What is only read: the image, the station, the restart and the supply.
// uses-cert: stamp GOLD 07E3-3EF1-ECBB-2EC6
struct FakeReadings {
    FakeImageState image;
    FakeWifi wifi;
    FakeControl control;
    power::PowerStatusCell power;
};

/// A board that lets an installation start: confirmed, online, analog off,
/// with something at the input.
// uses-cert: stamp GOLD 6A90-0FA2-81D3-EDE6
struct FakeBoard {
    FakeReadings read;
    platform_test::FakePowerDomain domain;
    recovery_shell::SlotClaim claim;
    recovery_shell::InstallLock lock{domain.gate, claim};
    recovery_shell::BoardInstallFacts facts{
        {read.image, read.wifi, read.control, read.power, domain.gate,
         lock}};

    // uses-cert: stamp GOLD 757A-0B77-30C4-609C
    FakeBoard() { feed(power::VbusPresence::Present); }

    /// A round of the power monitor with this at the input.
    // uses-cert: stamp GOLD 2BDA-544D-1F11-F792
    void feed(power::VbusPresence input)
    {
        power::PowerStatus status;
        status.reading = power::ChargerReading{.status = {}, .vbus = input};
        read.power.onRound(status, {});
    }
};

}  // namespace recovery_shell_test
