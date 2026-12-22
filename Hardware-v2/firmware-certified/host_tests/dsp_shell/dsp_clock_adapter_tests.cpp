// uses-cert: stamp-file GOLD 311B-CBDF-F7F3-1B75
/// @file
/// Host tests of the DSP clock over the board clock.

#include <gtest/gtest.h>

#include "dsp_shell/dsp_clock_adapter.hpp"
#include "dsp_shell_test_constants.hpp"
#include "instant_at.hpp"

namespace {

/// A board clock that reads what the test sets.
// uses-cert: stamp GOLD 170C-A7B8-9486-0257
class FakeClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD E7C5-DD83-E0D1-45E0
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return test_time::at(uptime);
    }

    /// Uptime read from now on.
    core::Delay<core::ms> uptime{0};
};

}  // namespace

/// The instant is the board's, without wrapping, read at each call.
// uses-cert: stamp GOLD 66F3-F693-5EA0-8CC3
TEST(DspClockAdapter, GivesTheInstantOfTheBoard)
{
    FakeClock board;
    const dsp_shell::DspClockAdapter clock{board};
    EXPECT_EQ(clock.now(), dsp::BootInstant{});
    board.uptime = core::Delay<core::ms>{dsp_shell_test::kLongUptimeMs};
    EXPECT_EQ(clock.now().sinceBoot().count(), dsp_shell_test::kLongUptimeMs);
}
