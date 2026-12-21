// uses-cert: stamp-file GOLD 3106-BCA2-F4F5-A359
/// @file
/// Test double of the time seams: a clock that only a wait moves.
#pragma once

#include <cstdint>

#include "radio/time_seams.hpp"

namespace radio_test {

/// Clock and delay in one: waitMs advances what nowMs reads, so the tests
/// run without real time.
// uses-cert: stamp GOLD EDCF-1F37-4392-177B
class FakeRadioTime final : public radio::IClockMs, public radio::IDelay {
public:
    /// Milliseconds that the waits have added up to.
    // uses-cert: stamp GOLD 04C5-E51B-B88F-1120
    [[nodiscard]] std::uint64_t nowMs() const override { return nowMs_; }

    /// Moves the clock by the time asked plus the scripted overshoot.
    // uses-cert: stamp GOLD 3137-364B-89B7-E810
    void waitMs(std::uint32_t ms) override { nowMs_ += ms + overshootMs_; }

    /// Makes every wait last longer than asked, like a busy scheduler.
    // uses-cert: stamp GOLD E22C-1A8F-803F-4AC9
    void oversleepBy(std::uint32_t ms) noexcept { overshootMs_ = ms; }

private:
    std::uint64_t nowMs_ = 0;
    std::uint32_t overshootMs_ = 0;
};

}  // namespace radio_test
