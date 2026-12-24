// uses-cert: stamp-file GOLD C6AF-F2F8-BD9C-9FB4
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
// uses-cert: stamp GOLD 7577-7929-97D0-CB4E
class FakeBusyWait final : public dsp_shell::IBusyWaitApi {
public:
    // uses-cert: stamp GOLD 5408-7DA7-7E91-B1C6
    void spin(Micros time) override { spins.push_back(time.value()); }

    /// Every spin asked for, in order.
    std::vector<std::int64_t> spins;
};

/// The delay over a tick of the given period.
// uses-cert: stamp GOLD 97F1-5285-D66F-220C
struct Rig {
    // uses-cert: stamp GOLD 1E50-65BA-48D0-BD2F
    explicit Rig(std::uint32_t periodMs) : rtos(periodMs) {}

    radio_shell_test::FakeRtosTickApi rtos;
    FakeBusyWait busy;
    dsp_shell::IdfDspDelay delay{rtos, busy};
};

using Spins = std::vector<std::int64_t>;
using Ticks = std::vector<std::uint32_t>;

}  // namespace

/// One millisecond spins for at least a thousand microseconds.
// uses-cert: stamp GOLD CB9C-7C41-872D-8AF6
TEST(IdfDspDelay, SpinsForOneMillisecond)
{
    Rig rig{kFastTickMs};
    rig.delay.waitMs(kSpunMs);
    EXPECT_EQ(rig.busy.spins, Spins{kSpunUs});
    EXPECT_EQ(rig.rtos.waits(), Ticks{});
}

/// A wait below the limit spins exactly as long as asked.
// uses-cert: stamp GOLD C744-508B-CC3E-1316
TEST(IdfDspDelay, SpinsBelowTheLimit)
{
    Rig rig{kFastTickMs};
    rig.delay.wait(Micros{kJustBelowUs});
    EXPECT_EQ(rig.busy.spins, Spins{kJustBelowUs});
    EXPECT_EQ(rig.rtos.waits(), Ticks{});
}

/// From the limit on the task sleeps, one spare tick included.
// uses-cert: stamp GOLD 9F4D-0C84-73F4-1BF1
TEST(IdfDspDelay, SleepsFromTheLimit)
{
    Rig rig{kFastTickMs};
    rig.delay.wait(Micros{kFirstSleptUs});
    EXPECT_EQ(rig.busy.spins, Spins{});
    EXPECT_EQ(rig.rtos.waits(), Ticks{kFirstSleptTicks});
}

/// Eleven milliseconds ask for enough ticks at both rates.
// uses-cert: stamp GOLD E83F-EF30-A8FC-9C59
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
// uses-cert: stamp GOLD 1140-B1AE-D8D9-79C4
TEST(IdfDspDelay, RoundsAPartOfAMillisecondUp)
{
    Rig rig{kFastTickMs};
    rig.delay.wait(Micros{kUnevenUs});
    EXPECT_EQ(rig.rtos.waits(), Ticks{kUnevenTicks});
}
