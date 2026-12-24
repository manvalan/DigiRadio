// uses-cert: stamp-file GOLD 4879-D401-80DA-E70C
/// @file
/// Test doubles of what the battery cut-off acts on: the standby and the
/// state of the update.
#pragma once

#include <expected>
#include <functional>
#include <vector>

#include "boot/wifi_roaming.hpp"
#include "composition/battery_cutoff.hpp"
#include "fake_gpio_pin.hpp"
#include "svc/source_control.hpp"

namespace composition_test {

/// Standby that notes whether the domain was still on when it muted.
// uses-cert: stamp GOLD D03B-78A5-29E6-027A
class RecordingStandby final : public svc::IStandby {
public:
    /// The enable line of the analog domain, when the test watches it.
    const platform_test::FakeGpioPin* enable = nullptr;
    /// Calls of enter.
    int entries = 0;
    /// Calls of enter made while the domain was powered.
    int entriesWhilePowered = 0;

    // uses-cert: stamp GOLD 7211-C57D-C268-B638
    std::expected<void, svc::SourceError> enter() override
    {
        ++entries;
        if (enable != nullptr &&
            enable->outputLevel() == core::PinLevel::High) {
            ++entriesWhilePowered;
        }
        return {};
    }

    // uses-cert: stamp GOLD EAA9-FD23-BC3C-9ECF
    std::expected<void, svc::SourceError> leave() override { return {}; }
};

/// State of an update the test sets.
// uses-cert: stamp GOLD AB49-D269-6E23-0656
class FakeOtaState final : public boot::IOtaState {
public:
    /// Whether an update is being received.
    bool running = false;

    // uses-cert: stamp GOLD 5A91-7EBB-D5F6-542A
    bool inProgress() const override { return running; }
};

/// Sleep that records its spans and returns.
// uses-cert: stamp GOLD C3D9-8229-8D4F-62CF
class FakePowerOff final : public power::IPowerOff {
public:
    /// Spans asked for, oldest first.
    std::vector<core::Delay<core::s>> sleeps;

    // uses-cert: stamp GOLD FD3E-1510-B09E-02C5
    void sleepFor(core::Delay<core::s> span) override
    {
        sleeps.push_back(span);
    }
};

/// Record of the cause that keeps it in memory, or fails.
// uses-cert: stamp GOLD 8162-7B79-CE01-0890
class FakeShutdownRecord final : public power::IShutdownRecord {
public:
    /// Causes recorded, oldest first.
    std::vector<power::ShutdownCause> causes;
    /// Whether the writes fail.
    bool failing = false;
    /// Called at each record, before it returns; nothing when empty.
    std::function<void()> onRecord;

    // uses-cert: stamp GOLD 75A6-3FA9-4CC6-DD3B
    platform::PlatformStatus record(power::ShutdownCause cause) override
    {
        causes.push_back(cause);
        if (onRecord) {
            onRecord();
        }
        if (failing) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        return {};
    }

    // uses-cert: stamp GOLD 41AE-5A0F-6758-B432
    power::ShutdownCause last() const override
    {
        return power::ShutdownCause::None;
    }
};

/// State of the running image the test sets.
// uses-cert: stamp GOLD FD48-FE2D-6F72-6B73
class FakeImageState final : public boot::IBootStateQuery {
public:
    /// The state answered.
    boot::BootImageState state = boot::BootImageState::Valid;

    // uses-cert: stamp GOLD 9E20-9106-FFC2-BA2B
    boot::BootImageState runningState() const noexcept override
    {
        return state;
    }
};

/// The three fakes of the shutdown, with their ports.
// uses-cert: stamp GOLD 6524-2D47-526D-8328
struct FakeShutdown {
    FakePowerOff power;
    FakeShutdownRecord record;
    FakeImageState image;
    composition::ShutdownPorts ports{power, record, image};
};

/// The two, with the ports the start is given; with the shutdown when the
/// test sets it.
// uses-cert: stamp GOLD 0456-4F93-F787-5C46
struct FakeCutoff {
    /// The ports over the fakes.
    // uses-cert: stamp GOLD A863-C153-7C02-FD2C
    composition::CutoffPorts ports()
    {
        return {standby, update, shutdown};
    }

    RecordingStandby standby;
    FakeOtaState update;
    /// The shutdown ports; none by default, as before the ship mode.
    const composition::ShutdownPorts* shutdown = nullptr;
};

}  // namespace composition_test
