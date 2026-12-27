// uses-cert: stamp-file GOLD F63A-A4F2-5617-E9A9
/// @file
/// The job over the fake toggle, a key the test holds and a source that is
/// the real ring with the test as its interrupt.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "button/button_job.hpp"
#include "button/edge_ring.hpp"
#include "power/i_sleep_ask.hpp"
#include "edges.hpp"
#include "toggle_fakes.hpp"

namespace button_test {

/// The BOOT pin as the test holds it.
// uses-cert: stamp GOLD 04BD-6D3F-2291-875D
class FakeKey final : public boot::IButton {
public:
    /// The level the test set.
    // uses-cert: stamp GOLD 982F-BCFE-69EF-165A
    [[nodiscard]] boot::ButtonLevel read() const override { return level; }

    /// Released unless the test presses.
    boot::ButtonLevel level{boot::ButtonLevel::Released};
};

/// Collects edges into a real ring once armed.
// uses-cert: stamp GOLD 129E-E6F1-E810-54B0
class FakeEdges final : public button::IEdgeSource {
public:
    /// Counts, and arms unless told to fail.
    // uses-cert: stamp GOLD 24DF-C8D6-4306-549F
    [[nodiscard]] platform::PlatformStatus arm() override
    {
        note();
        if (broken) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        return {};
    }

    /// What the ring holds.
    // uses-cert: stamp GOLD 1E57-69EC-013E-9FF4
    [[nodiscard]] button::EdgeBatch drain(
        std::span<button::Edge, button::kEdgeSlots> out) noexcept override
    {
        return ring.drain(out);
    }

    /// The interrupt: collects only once armed.
    // uses-cert: stamp GOLD C587-5849-B34F-ADB7
    void edge(std::int64_t ms, boot::ButtonLevel level) noexcept
    {
        if (arms > 0 && !broken) {
            ring.push(ms * kUsPerMs, level);
        }
    }

    /// Calls of arm().
    int arms{0};
    /// Whether arming fails.
    bool broken{false};
    /// The edges collected.
    button::EdgeRing ring{};

private:
    /// One more call of arm().
    // uses-cert: stamp GOLD 6782-43AC-07E9-08BE
    void note() { ++arms; }
};

/// The owner of the sleep: notes each ask in the log and answers as told.
// uses-cert: stamp GOLD 7FEE-AA97-3EEC-B5D6
class FakeSleepAsk final : public power::ISleepAsk {
public:
    /// Shares the log of the rig.
    // uses-cert: stamp GOLD FDAF-2292-286B-3292
    explicit FakeSleepAsk(std::vector<std::string>& calls) : log{calls} {}

    /// Notes the ask and answers what the test set.
    // uses-cert: stamp GOLD 2A4E-EBEC-2941-8CD0
    [[nodiscard]] std::expected<void, power::SleepRefusal> ask(
        core::Instant<core::ms> /*now*/) override
    {
        log.get().emplace_back("sleep");
        return answer;
    }

    /// Where the asks are noted.
    std::reference_wrapper<std::vector<std::string>> log;
    /// What the next asks answer.
    std::expected<void, power::SleepRefusal> answer{};
};

/// The job over its fakes.
// uses-cert: stamp GOLD 53BF-A680-5E26-B1CE
struct JobRig : ToggleRig {
    /// The pin.
    FakeKey key{};
    /// The edges.
    FakeEdges edges{};
    /// The owner of the sleep.
    FakeSleepAsk sleep{log};
    /// The job under test.
    button::ButtonJob job{{edges, toggle, sleep}};

    /// One round of the loop at that time.
    // uses-cert: stamp GOLD 0442-C798-9CDF-C670
    void tickAt(std::int64_t ms)
    {
        job.tick(core::Instant<core::ms>{core::Delay<core::ms>{ms}});
    }

    /// Boot complete and one round later.
    // uses-cert: stamp GOLD 7C77-D1B1-7916-05FD
    void run()
    {
        job.start(key);
        tickAt(kRunningMs);
    }

    /// A touch that starts at that time, the key down and up.
    // uses-cert: stamp GOLD FAA4-2754-D958-4722
    void touchAt(std::int64_t ms)
    {
        edges.edge(ms, boot::ButtonLevel::Pressed);
        edges.edge(ms + kTapMs, boot::ButtonLevel::Released);
        tickAt(ms + kTapMs + kSettleMs);
    }
};

}  // namespace button_test
