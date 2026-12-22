// uses-cert: stamp-file GOLD 4B74-7C29-6B5B-ED5C
/// @file
/// Test double of the time seams: a clock that only a wait moves.
#pragma once

#include <cstdint>

#include "radio/time_seams.hpp"

namespace radio_test {

/// Clock and delay in one: a wait advances what now reads, so the tests
/// run without real time.
// uses-cert: stamp GOLD 00E6-6272-12E4-01E2
class FakeRadioTime final : public core::IMonotonicClock,
                            public radio::IDelay {
public:
    /// The instant the waits have added up to.
    // uses-cert: stamp GOLD B269-7F64-FF30-A755
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{
            static_cast<std::int64_t>(nowMs_)}};
    }

    /// Milliseconds that the waits have added up to.
    // uses-cert: stamp GOLD 216B-F943-9CB4-74F4
    [[nodiscard]] std::uint64_t nowMs() const { return nowMs_; }

    /// Moves the clock by the time asked plus the scripted overshoot.
    // uses-cert: stamp GOLD BC2B-07E2-D3C5-986C
    void wait(core::Delay<core::ms> duration) override
    {
        waitMs(static_cast<std::uint32_t>(duration.value()));
    }

    /// The same, for a test that counts in milliseconds.
    // uses-cert: stamp GOLD 5497-9E1F-1E05-1E9D
    void waitMs(std::uint32_t ms) { nowMs_ += ms + overshootMs_; }

    /// Makes every wait last longer than asked, like a busy scheduler.
    // uses-cert: stamp GOLD E22C-1A8F-803F-4AC9
    void oversleepBy(std::uint32_t ms) noexcept { overshootMs_ = ms; }

private:
    std::uint64_t nowMs_ = 0;
    std::uint32_t overshootMs_ = 0;
};

}  // namespace radio_test
