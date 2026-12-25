// uses-cert: stamp-file GOLD 14DD-16A9-357C-A8BA
/// @file
/// Test doubles of what the battery cut-off acts on: the standby and the
/// state of the update.
#pragma once

#include <expected>

#include "boot/wifi_roaming.hpp"
#include "../sound_hold_fake.hpp"
#include "composition/battery_cutoff.hpp"
#include "fake_gpio_pin.hpp"
#include "svc/sleep_desk.hpp"
#include "svc/source_control.hpp"

namespace composition_test {

/// Standby that notes whether the domain was still on when it muted.
// uses-cert: stamp GOLD 44EA-9C1B-BEAB-964D
class RecordingStandby final : public svc::IStandby {
public:
    /// The enable line of the analog domain, when the test watches it.
    const platform_test::FakeGpioPin* enable = nullptr;
    /// Calls of enter.
    int entries = 0;
    /// Calls of enter made while the domain was powered.
    int entriesWhilePowered = 0;

    // uses-cert: stamp GOLD CD59-911B-3E53-93D7
    std::expected<void, svc::SourceError> enter() override
    {
        ++entries;
        if (enable != nullptr &&
            enable->outputLevel() == core::PinLevel::High) {
            ++entriesWhilePowered;
        }
        return {};
    }

    // uses-cert: stamp GOLD 3D6F-5DCE-DA8F-FDAC
    std::expected<void, svc::SourceError> leave() override { return {}; }
};

/// State of an update the test sets.
// uses-cert: stamp GOLD 854E-F4B5-CCE4-B0AE
class FakeOtaState final : public boot::IOtaState {
public:
    /// Whether an update is being received.
    bool running = false;

    // uses-cert: stamp GOLD 3A5A-A6A8-B824-3CBD
    bool inProgress() const override { return running; }
};

/// The analog supply as the mailbox of the sleep asks it: on.
// uses-cert: stamp GOLD 52DE-4055-6B1A-F4D7
class PoweredSupply final : public svc::IAnalogStatus {
public:
    // uses-cert: stamp GOLD DE7B-078D-AB6C-53CE
    bool analogOn() const override { return true; }

    // uses-cert: stamp GOLD 8747-7F6B-36C1-BA6F
    core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first();
    }
};

/// All of them, with the ports the start is given.
// uses-cert: stamp GOLD 6764-8D4D-81C4-FFE8
struct FakeCutoff {
    /// The ports over the two fakes.
    // uses-cert: stamp GOLD 1350-C3E4-6164-8831
    composition::CutoffPorts ports()
    {
        return {standby, update, desk, asleep};
    }

    RecordingStandby standby;
    /// The hold of the standby.
    hold_test::FakeSoundHold asleep;
    FakeOtaState update;
    PoweredSupply supply;
    /// The mailbox of the sleep timer.
    svc::SleepDesk desk{supply};
};

}  // namespace composition_test
