// uses-cert: stamp-file GOLD ED03-380D-6777-90F1
/// @file
/// The bridge on fakes: guards, session control, exchange and DSP side.
#pragma once

#include <chrono>
#include <cstddef>
#include <atomic>
#include <thread>

#include "bridge_test_constants.hpp"
#include "dsp/bridge_tick.hpp"
#include "fakes.hpp"
#include "platform_core/command_key_for_tests.hpp"

namespace dsp::test {

/// Update, heap and U14 as a test sets them.
// uses-cert: stamp GOLD EC45-A73C-317C-8B12
class FakeGuards final : public IUpdateActivity,
                         public IMemoryBudget,
                         public IU14Activity,
                         public IU14Trust {
public:
    /// Whether an update runs.
    // uses-cert: stamp GOLD 557C-DB40-86DA-0F0F
    [[nodiscard]] bool inProgress() const override { return update; }

    /// The free block set by the test.
    // uses-cert: stamp GOLD 6607-3E54-63FC-1045
    [[nodiscard]] ByteCount largestFreeBlock() const override
    {
        return ByteCount{freeBytes};
    }

    /// The U14 work set by the test.
    // uses-cert: stamp GOLD D7B4-5282-BE3E-0118
    [[nodiscard]] U14Activity activity() const override { return u14; }

    /// Counts the invalidations.
    // uses-cert: stamp GOLD 0DE8-DA09-3E18-5ECE
    void invalidate() override { ++invalidations; }

    /// An update is being received.
    std::atomic<bool> update{false};
    /// Largest free block.
    std::size_t freeBytes = kAmpleBlock;
    /// Work on U14.
    U14Activity u14 = U14Activity::Idle;
    /// Times U14 was marked unverified.
    std::size_t invalidations = 0;
};

/// The controller with its guards.
// uses-cert: stamp GOLD D684-3089-72C2-861D
struct ControlRig {
    fakes::FakeAnalogPower power;
    FakeGuards guards;
    fakes::FakeDspClock clock;
    ProgramOriginTracker origin;
    BridgeController control{
        {power, guards, guards, guards}, clock, guards, origin};
    platform::ExplicitCommand command =
        platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(),
            platform::CommandSource::Http);

    /// Opens for the test peer in this scope.
    // uses-cert: stamp GOLD 21BE-1B20-F11B-7C1A
    std::expected<void, BridgeError> open(
        BridgeScope scope = BridgeScope::Parameters)
    {
        return control.open(command, {kBridgePeer, scope});
    }
};

/// The DSP side of the bridge on a fake chip.
// uses-cert: stamp GOLD 6911-DB14-5D5D-3CEE
struct DspSideRig : ControlRig {
    fakes::CallLog log;
    fakes::FakeAdauBus bus{log};
    fakes::FakeDelay delay{log};
    SigmaBridgeCore core{bus, delay, SigmaPolicy{power}, origin};
    BridgeExchange exchange;
    BridgeTick tick{control, exchange, core};
};

/// The DSP task serving the bridge until the end of the scope.
// uses-cert: stamp GOLD A612-EE01-6C9D-7EC9
class DspThread {
public:
    /// Starts to serve.
    // uses-cert: stamp GOLD 14F6-8100-7208-B5E8
    explicit DspThread(BridgeTick& tick)
        : thread_([&tick](const std::stop_token& stop) {
              while (!stop.stop_requested()) {
                  tick.serveFor(kShortWait);
              }
          })
    {
    }

private:
    std::jthread thread_;
};

}  // namespace dsp::test
