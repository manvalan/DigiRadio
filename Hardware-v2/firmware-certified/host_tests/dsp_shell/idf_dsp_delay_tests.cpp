// uses-cert: stamp-file GOLD 7ACD-BB73-9008-540E
/// @file
/// Host tests of the DSP delay: when it spins, when it sleeps, and that it
/// never rounds down.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "dsp_shell/idf_dsp_delay.hpp"
#include "dsp_shell_test_constants.hpp"
#include "radio_shell/fake_rtos_tick_api.hpp"

namespace {

using namespace dsp_shell_test;
using Micros = core::Delay<core::us>;

/// Records every spin, in microseconds.
// uses-cert: stamp GOLD BF7A-BF41-6DDF-D011
class FakeBusyWait final : public dsp_shell::IBusyWaitApi {
public:
    // uses-cert: stamp GOLD F6F0-8F64-67D4-2F45
    void spin(Micros time) override { spins.push_back(time.value()); }

    /// Every spin asked for, in order.
    std::vector<std::int64_t> spins;
};

/// The delay over a tick of the given period.
// uses-cert: stamp GOLD F81C-FFBA-DD2C-4D1E
struct Rig {
    // uses-cert: stamp GOLD F7A7-3CF6-4861-FF9B
    explicit Rig(std::uint32_t periodMs) : rtos(periodMs) {}

    radio_shell_test::FakeRtosTickApi rtos;
    FakeBusyWait busy;
    dsp_shell::IdfDspDelay delay{rtos, busy};
};

using Spins = std::vector<std::int64_t>;
using Ticks = std::vector<std::uint32_t>;

}  // namespace

/// One millisecond spins for at least a thousand microseconds.
// uses-cert: stamp GOLD 56B7-0635-FA08-E3B0
TEST(IdfDspDelay, SpinsForOneMillisecond)
{
    Rig rig{kFastTickMs};
    rig.delay.waitMs(kSpunMs);
    EXPECT_EQ(rig.busy.spins, Spins{kSpunUs});
    EXPECT_EQ(rig.rtos.waits(), Ticks{});
}

/// A wait below the limit spins exactly as long as asked.
// uses-cert: stamp GOLD 5550-4C5C-0608-145E
TEST(IdfDspDelay, SpinsBelowTheLimit)
{
    Rig rig{kFastTickMs};
    rig.delay.wait(Micros{kJustBelowUs});
    EXPECT_EQ(rig.busy.spins, Spins{kJustBelowUs});
    EXPECT_EQ(rig.rtos.waits(), Ticks{});
}

/// From the limit on the task sleeps, one spare tick included.
// uses-cert: stamp GOLD 80E8-C87E-29ED-558E
TEST(IdfDspDelay, SleepsFromTheLimit)
{
    Rig rig{kFastTickMs};
    rig.delay.wait(Micros{kFirstSleptUs});
    EXPECT_EQ(rig.busy.spins, Spins{});
    EXPECT_EQ(rig.rtos.waits(), Ticks{kFirstSleptTicks});
}

/// Eleven milliseconds ask for enough ticks at both rates.
// uses-cert: stamp GOLD FB8F-D9A1-4258-88E0
TEST(IdfDspDelay, SleepsAtLeastTheWait)
{
    Rig fast{kFastTickMs};
    fast.delay.waitMs(kSleptMs);
    EXPECT_EQ(fast.rtos.waits(), Ticks{kSleptFastTicks});
    Rig slow{kSlowTickMs};
    slow.delay.waitMs(kSleptMs);
    EXPECT_EQ(slow.rtos.waits(), Ticks{kSleptSlowTicks});
}

/// A part of a millisecond counts as a whole one.
// uses-cert: stamp GOLD 4EF0-7B2A-1154-7AC2
TEST(IdfDspDelay, RoundsAPartOfAMillisecondUp)
{
    Rig rig{kFastTickMs};
    rig.delay.wait(Micros{kUnevenUs});
    EXPECT_EQ(rig.rtos.waits(), Ticks{kUnevenTicks});
}
