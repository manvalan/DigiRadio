// uses-cert: stamp-file GOLD 7657-F6AC-23BA-09D9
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
// uses-cert: stamp GOLD F335-68F1-789B-0FE4
class FakeGuards final : public IUpdateActivity,
                         public IMemoryBudget,
                         public IU14Activity,
                         public IU14Trust {
public:
    /// Whether an update runs.
    // uses-cert: stamp GOLD C990-42EB-BCC8-7AB3
    [[nodiscard]] bool inProgress() const override { return update; }

    /// The free block set by the test.
    // uses-cert: stamp GOLD 0AEB-B63D-72BE-BC7A
    [[nodiscard]] ByteCount largestFreeBlock() const override
    {
        return ByteCount{freeBytes};
    }

    /// The U14 work set by the test.
    // uses-cert: stamp GOLD 0699-474B-203E-4A76
    [[nodiscard]] U14Activity activity() const override { return u14; }

    /// Counts the invalidations.
    // uses-cert: stamp GOLD 8E0F-3587-8456-8547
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
// uses-cert: stamp GOLD 3665-3E57-00DA-876A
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
    // uses-cert: stamp GOLD 908A-8982-5656-FEB0
    std::expected<void, BridgeError> open(
        BridgeScope scope = BridgeScope::Parameters)
    {
        return control.open(command, {kBridgePeer, scope});
    }
};

/// The DSP side of the bridge on a fake chip.
// uses-cert: stamp GOLD 0CD6-4AB2-8AD6-4478
struct DspSideRig : ControlRig {
    fakes::CallLog log;
    fakes::FakeAdauBus bus{log};
    fakes::FakeDelay delay{log};
    SigmaBridgeCore core{bus, delay, SigmaPolicy{power}, origin};
    BridgeExchange exchange;
    BridgeTick tick{control, exchange, core};
};

/// The DSP task serving the bridge until the end of the scope.
// uses-cert: stamp GOLD A487-4967-20E8-FAAB
class DspThread {
public:
    /// Starts to serve.
    // uses-cert: stamp GOLD 7A0A-2BF6-951C-5EFB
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
