// uses-cert: stamp-file GOLD 983B-B6B1-4D89-8F98
/// @file
/// Test double of the time seams: a clock that only a wait moves.
#pragma once

#include <cstdint>

#include "radio/time_seams.hpp"

namespace radio_test {

/// Clock and delay in one: a wait advances what now reads, so the tests
/// run without real time.
// uses-cert: stamp GOLD D54F-815F-8216-5A44
class FakeRadioTime final : public core::IMonotonicClock,
                            public radio::IDelay {
public:
    /// The instant the waits have added up to.
    // uses-cert: stamp GOLD C648-B471-D00E-71AC
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{
            static_cast<std::int64_t>(nowMs_)}};
    }

    /// Milliseconds that the waits have added up to.
    // uses-cert: stamp GOLD 7226-28FF-AB46-F840
    [[nodiscard]] std::uint64_t nowMs() const { return nowMs_; }

    /// Moves the clock by the time asked plus the scripted overshoot.
    // uses-cert: stamp GOLD 5D60-4BDC-B675-907E
    void wait(core::Delay<core::ms> duration) override
    {
        waitMs(static_cast<std::uint32_t>(duration.value()));
    }

    /// The same, for a test that counts in milliseconds.
    // uses-cert: stamp GOLD 9897-1DEF-0BF2-F641
    void waitMs(std::uint32_t ms) { nowMs_ += ms + overshootMs_; }

    /// Makes every wait last longer than asked, like a busy scheduler.
    // uses-cert: stamp GOLD D5F5-4C3F-19F3-BF26
    void oversleepBy(std::uint32_t ms) noexcept { overshootMs_ = ms; }

private:
    std::uint64_t nowMs_ = 0;
    std::uint32_t overshootMs_ = 0;
};

}  // namespace radio_test
