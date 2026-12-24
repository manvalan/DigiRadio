// uses-cert: stamp-file GOLD 0531-2FF3-4366-980A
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
// uses-cert: stamp GOLD 4CD8-A0D6-CA90-C029
struct Bench {
    dsp::test::Board board;
    dsp::CoreProbe probe{board.registers};
    dsp::CoreWatch watch{probe};

    /// Restarts the watch and starts its period.
    // uses-cert: stamp GOLD 820F-CD8D-E516-F7E3
    Bench()
    {
        serve(dsp::test::kCoreRunning);
        watch.restart();
        observe();
    }

    /// Makes the core status read this.
    // uses-cert: stamp GOLD C071-5EEB-CFD3-90E1
    void serve(std::uint16_t word)
    {
        board.bus.serve(dsp::test::kCoreStatusAddress,
                        dsp::test::registerBytes(word));
    }

    /// Lets the watch look at the time of the clock.
    // uses-cert: stamp GOLD 06CA-6751-8A80-C24E
    void observe() { watch.observe(board.clock.now()); }

    /// The same after this much time.
    // uses-cert: stamp GOLD 50C5-1507-CF5B-4EF7
    void observeAfter(std::chrono::milliseconds wait)
    {
        board.clock.advance(wait);
        observe();
    }

    /// Reads of the chip so far.
    // uses-cert: stamp GOLD C2A9-5D8C-F572-14F8
    [[nodiscard]] std::size_t checks() const { return board.log.size(); }
};

}  // namespace

/// Before any start nothing is known and nothing is claimed.
// uses-cert: stamp GOLD 7AEA-1345-8E05-5E91
TEST(CoreWatch, StartsUnknown)
{
    const dsp::fakes::FakeCoreProbe probe;
    const dsp::CoreWatch watch{probe};
    EXPECT_EQ(watch.view().seen, CoreSeen::Unknown);
    EXPECT_FALSE(watch.view().value);
}

/// The start proved the core: Running, and no read before the period.
// uses-cert: stamp GOLD 8C4E-AA3A-5923-59C3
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
// uses-cert: stamp GOLD 370E-780D-1FFE-2598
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
// uses-cert: stamp GOLD 438E-83A4-7816-CF32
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
// uses-cert: stamp GOLD 5E05-72E1-792C-1FA0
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
