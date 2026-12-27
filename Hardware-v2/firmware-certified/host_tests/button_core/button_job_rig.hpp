// uses-cert: stamp-file GOLD E7CB-333E-D823-9E7B
/// @file
/// The job over the fake toggle, a key the test holds and a source that is
/// the real ring with the test as its interrupt.
#pragma once

#include "button/button_job.hpp"
#include "button/edge_ring.hpp"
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

/// The job over its fakes.
// uses-cert: stamp GOLD 1B90-FA4B-9AAD-64F2
struct JobRig : ToggleRig {
    /// The pin.
    FakeKey key{};
    /// The edges.
    FakeEdges edges{};
    /// The job under test.
    button::ButtonJob job{{edges, toggle}};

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
