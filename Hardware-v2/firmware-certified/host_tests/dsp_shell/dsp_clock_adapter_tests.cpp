// uses-cert: stamp-file GOLD 119B-F64A-9B67-4757
/// @file
/// Host tests of the DSP clock over the board clock.

#include <gtest/gtest.h>

#include "dsp_shell/dsp_clock_adapter.hpp"
#include "dsp_shell_test_constants.hpp"
#include "instant_at.hpp"

namespace {

/// A board clock that reads what the test sets.
// uses-cert: stamp GOLD 68DB-5C8A-D91D-C632
class FakeClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 322F-356E-D0D2-C0AB
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return test_time::at(uptime);
    }

    /// Uptime read from now on.
    core::Delay<core::ms> uptime{0};
};

}  // namespace

/// The instant is the board's, without wrapping, read at each call.
// uses-cert: stamp GOLD 051C-16C4-9909-31C1
TEST(DspClockAdapter, GivesTheInstantOfTheBoard)
{
    FakeClock board;
    const dsp_shell::DspClockAdapter clock{board};
    EXPECT_EQ(clock.now(), dsp::BootInstant{});
    board.uptime = core::Delay<core::ms>{dsp_shell_test::kLongUptimeMs};
    EXPECT_EQ(clock.now().sinceBoot().count(), dsp_shell_test::kLongUptimeMs);
}
