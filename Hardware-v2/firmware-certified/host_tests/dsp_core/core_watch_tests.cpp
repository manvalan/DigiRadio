// uses-cert: stamp-file GOLD EC3C-837D-F99E-A423
/// @file
/// Host tests of the supervision of the core: when it is read again and when
/// it counts as lost.

#include <chrono>
#include <cstdint>

#include <gtest/gtest.h>

#include "dsp/core_probe.hpp"
#include "dsp/core_watch.hpp"
#include "dsp/dsp_service_constants.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"
#include "service_bench.hpp"

namespace {

using dsp::CoreSeen;

/// A watch over the real probe on a fake chip, with the core just proven
/// running and the first period started.
// uses-cert: stamp GOLD 9B12-09C9-29CC-2692
struct Bench {
    dsp::test::Board board;
    dsp::CoreProbe probe{board.registers};
    dsp::CoreWatch watch{probe};

    /// Restarts the watch and starts its period.
    // uses-cert: stamp GOLD 50D0-D55D-C24B-714C
    Bench()
    {
        serve(dsp::test::kCoreRunning);
        watch.restart();
        observe();
    }

    /// Makes the core status read this.
    // uses-cert: stamp GOLD 1DAC-37EE-A726-085B
    void serve(std::uint16_t word)
    {
        board.bus.serve(dsp::test::kCoreStatusAddress,
                        dsp::test::registerBytes(word));
    }

    /// Lets the watch look at the time of the clock.
    // uses-cert: stamp GOLD 3C2F-2C00-C574-DA89
    void observe() { watch.observe(board.clock.now()); }

    /// The same after this much time.
    // uses-cert: stamp GOLD B054-1FEF-360F-9481
    void observeAfter(std::chrono::milliseconds wait)
    {
        board.clock.advance(wait);
        observe();
    }

    /// Reads of the chip so far.
    // uses-cert: stamp GOLD AC83-7E6E-B2C0-1B97
    [[nodiscard]] std::size_t checks() const { return board.log.size(); }
};

}  // namespace

/// Before any start nothing is known and nothing is claimed.
// uses-cert: stamp GOLD 71CF-52DF-614F-7A4E
TEST(CoreWatch, StartsUnknown)
{
    const dsp::fakes::FakeCoreProbe probe;
    const dsp::CoreWatch watch{probe};
    EXPECT_EQ(watch.view().seen, CoreSeen::Unknown);
    EXPECT_FALSE(watch.view().value);
}

/// The start proved the core: Running, and no read before the period.
// uses-cert: stamp GOLD DF29-64EB-F820-C47C
TEST(CoreWatch, ReadsOnlyOncePerPeriod)
{
    Bench bench;
    EXPECT_EQ(bench.watch.view().seen, CoreSeen::Running);
    bench.observeAfter(dsp::kCoreCheckPeriod - std::chrono::milliseconds{1});
    EXPECT_EQ(bench.checks(), 0U);
    bench.observeAfter(std::chrono::milliseconds{1});
    EXPECT_EQ(bench.checks(), 1U);
    bench.observeAfter(dsp::kDspServicePeriod);
    EXPECT_EQ(bench.checks(), 1U);
}

/// A bad read is checked again at the next tick; a good one clears it.
// uses-cert: stamp GOLD B71E-897A-B1F3-1D71
TEST(CoreWatch, ChecksASuspectAgainAtTheNextTick)
{
    Bench bench;
    bench.serve(dsp::test::kStoppedCore);
    bench.observeAfter(dsp::kCoreCheckPeriod);
    EXPECT_EQ(bench.watch.view().seen, CoreSeen::Suspect);
    EXPECT_FALSE(bench.watch.view().value);
    bench.serve(dsp::test::kCoreRunning);
    bench.observeAfter(dsp::kDspServicePeriod);
    EXPECT_EQ(bench.watch.view().seen, CoreSeen::Running);
    EXPECT_TRUE(bench.watch.view().value);
}

/// Three bad reads in a row lose the core, for good.
// uses-cert: stamp GOLD 5D89-7CEA-C3F5-6889
TEST(CoreWatch, LosesTheCoreAfterTheStrikes)
{
    Bench bench;
    bench.serve(dsp::test::kStoppedCore);
    bench.observeAfter(dsp::kCoreCheckPeriod);
    for (std::uint8_t strike = 1; strike < dsp::kCoreCheckStrikes; ++strike) {
        bench.observeAfter(dsp::kDspServicePeriod);
    }
    EXPECT_EQ(bench.watch.view().seen, CoreSeen::Lost);
    bench.serve(dsp::test::kCoreRunning);
    bench.observeAfter(dsp::kCoreCheckPeriod);
    EXPECT_EQ(bench.watch.view().seen, CoreSeen::Lost);
    EXPECT_EQ(bench.checks(), dsp::kCoreCheckStrikes);
}

/// A new start clears a lost core; forgetting leaves nothing known.
// uses-cert: stamp GOLD DE01-8F81-F49B-10A2
TEST(CoreWatch, RestartsAndForgets)
{
    Bench bench;
    bench.serve(dsp::test::kStoppedCore);
    bench.observeAfter(dsp::kCoreCheckPeriod);
    bench.watch.restart();
    EXPECT_EQ(bench.watch.view().seen, CoreSeen::Running);
    bench.watch.forget();
    EXPECT_EQ(bench.watch.view().seen, CoreSeen::Unknown);
    EXPECT_FALSE(bench.watch.view().value);
}
