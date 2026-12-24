// uses-cert: stamp-file GOLD B54B-9F01-086F-3565
/// @file
/// Test doubles of what the battery cut-off acts on: the standby and the
/// state of the update.
#pragma once

#include <expected>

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

/// The two, with the ports the start is given.
// uses-cert: stamp GOLD 33C5-53CB-77C5-AABB
struct FakeCutoff {
    /// The ports over the two fakes.
    // uses-cert: stamp GOLD 8954-1067-5CFF-8CC5
    composition::CutoffPorts ports() { return {standby, update}; }

    RecordingStandby standby;
    FakeOtaState update;
};

}  // namespace composition_test
