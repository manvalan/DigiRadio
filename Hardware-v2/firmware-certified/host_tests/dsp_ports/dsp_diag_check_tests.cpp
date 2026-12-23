// uses-cert: stamp-file GOLD 2FE1-0600-E71B-F75B
/// @file
/// Host tests of the diag check of the DSP, over the real task tick and the
/// real registry.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <thread>

#include "../diag_core/diag_fakes.hpp"
#include "dsp/dsp_service_constants.hpp"
#include "dsp_ports/dsp_diag_check.hpp"
#include "dsp_ports/dsp_diag_constants.hpp"
#include "dsp_ports_test_constants.hpp"
#include "dsp_test_constants.hpp"
#include "task_bench.hpp"

namespace dsp_ports {
namespace {

using diag::Outcome;

/// The DSP task on fake hardware, its check and the registry over it.
// uses-cert: stamp GOLD CB21-242D-6A62-5F87
struct CheckBench : dsp::test::TaskBench {
    // uses-cert: stamp GOLD 9874-E5ED-33AC-0332
    CheckBench()
    {
        EXPECT_TRUE(
            registry.add(diag::PeripheralCheck::Dsp, check).has_value());
    }

    /// One period of the task.
    // uses-cert: stamp GOLD 435B-9744-E75A-CDC2
    void period()
    {
        board.clock.advance(dsp::kDspServicePeriod);
        task.tick();
    }

    /// Ticks until the watch has read the core this many times over.
    // uses-cert: stamp GOLD C5F3-C038-7D3D-91EB
    void watchCore()
    {
        for (int look = 0; look < dsp::kCoreCheckStrikes; ++look) {
            board.clock.advance(dsp::kCoreCheckPeriod);
            task.tick();
        }
    }

    /// What the registry says of the DSP now.
    // uses-cert: stamp GOLD DDBA-AD91-40C9-68E1
    diag::Reading reading()
    {
        uptime.uptime = static_cast<std::uint64_t>(
            board.clock.now().sinceBoot().count());
        return registry.reading(diag::PeripheralCheck::Dsp);
    }

    diag_test::FakeClock uptime;
    diag::DiagRegistry registry{uptime, diag_test::allExpected()};
    DspDiagCheck check{snapshot, board.power};
};

/// Outcome and words of a reading.
// uses-cert: stamp GOLD C389-48EC-29CA-CACD
void expectReading(const diag::Reading& reading, Outcome outcome,
                   std::string_view detail)
{
    EXPECT_EQ(reading.outcome, outcome);
    EXPECT_EQ(std::string_view{reading.detail.data()}, detail);
}

// uses-cert: stamp GOLD B32D-A9A2-72F2-9C3B
TEST(DspDiagCheck, DoesNotRunBeforeTheFirstStatus)
{
    CheckBench bench;
    expectReading(bench.reading(), Outcome::NotRun, kDspStartingDetail);
}

// uses-cert: stamp GOLD ED84-A9A7-2F55-3177
TEST(DspDiagCheck, PassesOnceTheProgramRuns)
{
    CheckBench bench;
    bench.period();
    expectReading(bench.reading(), Outcome::Passed, diag::kOkDetail);
}

// uses-cert: stamp GOLD 83CC-CC54-C693-2C12
TEST(DspDiagCheck, DoesNotRunAsSoonAsTheSupplyGoes)
{
    CheckBench bench;
    bench.period();
    bench.board.power.switchOff();
    expectReading(bench.reading(), Outcome::NotRun, kDspAnalogOffDetail);
    bench.period();
    expectReading(bench.reading(), Outcome::NotRun, kDspAnalogOffDetail);
}

// uses-cert: stamp GOLD B7E3-3A23-2DC4-D7D6
TEST(DspDiagCheck, FailsWithTheCauseOfAFailedStart)
{
    CheckBench bench;
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kSilentLow);
    bench.period();
    expectReading(bench.reading(), Outcome::Failed, "pll_no_lock");
}

// uses-cert: stamp GOLD F199-C23F-C0D0-0B9D
TEST(DspDiagCheck, NamesEveryCauseOfAFailedState)
{
    CheckBench bench;
    for (std::size_t at = 0; at < kDspErrorDetails.size(); ++at) {
        dsp::DspSnapshot status;
        status.state = dsp::DspState::Failed;
        status.lastError = static_cast<dsp::DspError>(at);
        bench.snapshot.publish(status);
        expectReading(bench.reading(), Outcome::Failed,
                      kDspErrorDetails[at]);
    }
}

// uses-cert: stamp GOLD 5C5C-FA71-3457-49E7
TEST(DspDiagCheck, FailsWhileTheCoreIsNotSeenAndPassesWhenItIsBack)
{
    CheckBench bench;
    bench.period();
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kSilentLow);
    bench.period();
    bench.board.clock.advance(dsp::kCoreCheckPeriod);
    bench.task.tick();
    expectReading(bench.reading(), Outcome::Failed, "core_not_running");
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kCoreRunning);
    bench.period();
    expectReading(bench.reading(), Outcome::Passed, diag::kOkDetail);
}

// uses-cert: stamp GOLD 6A0E-F09C-2321-FA69
TEST(DspDiagCheck, FailsOnALostCoreUntilANewStartSucceeds)
{
    CheckBench bench;
    bench.period();
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kSilentLow);
    bench.period();
    bench.watchCore();
    expectReading(bench.reading(), Outcome::Failed, "core_not_running");
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kCoreRunning);
    bench.board.power.switchOff();
    bench.period();
    bench.board.power.switchOn();
    bench.period();
    expectReading(bench.reading(), Outcome::Passed, diag::kOkDetail);
}

// uses-cert: stamp GOLD 36B3-C345-F5D2-483B
TEST(DspDiagCheck, FailsWhileTheChipHoldsAForeignProgram)
{
    CheckBench bench;
    bench.period();
    bench.origin.markForeign();
    bench.period();
    expectReading(bench.reading(), Outcome::Failed, "foreign_program");
    bench.origin.firmwareLoaded();
    bench.period();
    expectReading(bench.reading(), Outcome::Passed, diag::kOkDetail);
}

// uses-cert: stamp GOLD 9163-FA1F-0840-C63A
TEST(DspDiagCheck, DoesNotRunWhileTheChipIsLent)
{
    CheckBench bench;
    bench.period();
    ASSERT_TRUE(bench.service.beginMaintenance().has_value());
    bench.period();
    expectReading(bench.reading(), Outcome::NotRun, kDspMaintenanceDetail);
}

// uses-cert: stamp GOLD CCE3-C2C6-4EF3-E026
TEST(DspDiagCheck, StaysFreshAsLongAsTheTaskTicks)
{
    CheckBench bench;
    const std::chrono::milliseconds limit{diag::kLiveMaxAgeMs};
    const auto periods = 2 * (limit / dsp::kDspServicePeriod);
    for (long at = 0; at < periods; ++at) {
        bench.period();
        ASSERT_EQ(bench.reading().outcome, Outcome::Passed);
    }
}

// uses-cert: stamp GOLD 2133-C65B-43FD-BC1F
TEST(DspDiagCheck, GoesStaleWhenTheTaskStops)
{
    CheckBench bench;
    bench.period();
    const std::chrono::milliseconds limit{diag::kLiveMaxAgeMs};
    bench.board.clock.advance(limit + dsp::kDspServicePeriod);
    expectReading(bench.reading(), Outcome::NotRun, diag::kStaleDetail);
}

// uses-cert: stamp GOLD 61EF-765F-6CDA-38B4
TEST(DspDiagCheck, IsReadByAnotherTaskWhileTheTaskPublishes)
{
    CheckBench bench;
    bench.period();
    std::thread reader{[&bench] {
        for (int look = 0; look < test::kConcurrentReads; ++look) {
            EXPECT_EQ(bench.check.read().outcome, Outcome::Passed);
        }
    }};
    for (int tick = 0; tick < test::kConcurrentReads; ++tick) {
        bench.period();
    }
    reader.join();
}

}  // namespace
}  // namespace dsp_ports
