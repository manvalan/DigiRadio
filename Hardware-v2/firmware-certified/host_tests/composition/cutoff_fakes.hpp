// uses-cert: stamp-file GOLD BD1F-5CFE-03C6-8F68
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

/// The two, with the ports the start is given.
// uses-cert: stamp GOLD 2904-6D8C-45A3-5723
struct FakeCutoff {
    /// The ports over the two fakes.
    // uses-cert: stamp GOLD 8996-1A8B-3C23-E9F2
    composition::CutoffPorts ports() { return {standby, update}; }

    RecordingStandby standby;
    FakeOtaState update;
};

}  // namespace composition_test
